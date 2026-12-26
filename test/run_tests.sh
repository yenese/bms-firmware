#!/usr/bin/env bash
# SIL testlerini derler, çalıştırır ve TEST_RAPORU.md üretir.
#
#   ./run_tests.sh                  hepsi (derleme denetimi + bütün süitler + rapor)
#   ./run_tests.sh common drv_bq    yalnız adı verilen süitler (TEST_RAPORU.md değişmez)
#   ./run_tests.sh --list           test listesi (ID | açıklama | gereksinim)
#   ./run_tests.sh --check          yalnız üretim kaynaklarının derleme denetimi

TEST_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$TEST_DIR/.." || exit 2

if [ -x /c/msys64/ucrt64/bin/gcc.exe ]; then
    export PATH="/c/msys64/ucrt64/bin:$PATH"
fi
CC="${CC:-gcc}"
command -v "$CC" >/dev/null || { echo "Derleyici bulunamadı: $CC"; exit 2; }

mode=run
selected=()
for arg in "$@"; do
    case "$arg" in
        --list)  mode=list ;;
        --check) mode=check ;;
        -h|--help) sed -n '2,8p' "$TEST_DIR/run_tests.sh"; exit 0 ;;
        -*) echo "Bilinmeyen seçenek: $arg"; exit 2 ;;
        *) selected+=("${arg%/}") ;;
    esac
done

BUILD=test/build
REPORT=test/TEST_RAPORU.md
INCLUDES=(-I. -Itest/framework -Itest/fakes/hal -Itest/fakes/freertos -Itest/fakes/bsp -Itest/fakes/bq76952
          -Ibms/common -Ibms/drivers/bsp -Ibms/drivers/bq76952 -Ibms/system -Ibms/app/estimation/core)
for dir in bms/app/*/; do
    INCLUDES+=("-I${dir%/}")
done
CFLAGS=(-std=gnu11 -Wall -Wextra -Werror -g -O0 -finput-charset=utf-8 -fexec-charset=utf-8)

compile() {
    local src="$1" outdir="$2"
    shift 2
    local obj="$outdir/${src//\//__}.o"
    "$CC" "${CFLAGS[@]}" "${INCLUDES[@]}" "$@" -c "$src" -o "$obj" || return 1
    OBJECTS+=("$obj")
}

check_production() {
    local out="$BUILD/_check" failed=0 count=0 src
    OBJECTS=()
    rm -rf "$out"
    mkdir -p "$out"
    for src in bms/common/*.c bms/drivers/bq76952/*.c bms/drivers/bsp/*.c bms/app/*/*.c bms/app/estimation/core/*.c \
               bms/system/pack_cells.c bms/system/rtos_obj.c; do
        [ "$src" = bms/drivers/bsp/bsp_flash.c ] && src=test/fakes/hal/bsp_flash_host.c
        count=$((count + 1))
        compile "$src" "$out" || failed=$((failed + 1))
    done
    CHECK_TEXT="$count kaynak dosya -Wall -Wextra -Werror ile derlendi, $failed hatalı (bms/system/system.c kapsam dışı)"
    echo "Derleme denetimi: $CHECK_TEXT"
    [ "$failed" -eq 0 ]
}

# suite.txt satırları: kaynak yolu (proje köküne göre), @hal, @bsp, @bq, @freertos ya da "cflags: ..."
build_suite() {
    local suite="$1" dir="test/suites/$1" out="$BUILD/$1" line src
    local sources=() flags=() matches
    rm -rf "$out"
    mkdir -p "$out"
    [ -f "$dir/suite.txt" ] || { echo "$dir/suite.txt yok"; return 1; }
    while IFS= read -r line || [ -n "$line" ]; do
        line="${line%%#*}"
        line="${line//$'\r'/}"
        line="${line#"${line%%[![:space:]]*}"}"
        line="${line%"${line##*[![:space:]]}"}"
        [ -z "$line" ] && continue
        case "$line" in
            cflags:*)  read -r -a matches <<< "${line#cflags:}"; flags+=("${matches[@]}") ;;
            @hal)      sources+=(test/fakes/hal/fake_hal.c) ;;
            @bsp)      sources+=(test/fakes/bsp/*.c) ;;
            @bq)       sources+=(test/fakes/bq76952/*.c) ;;
            @freertos) sources+=(test/fakes/freertos/*.c) ;;
            *)         sources+=("$line") ;;
        esac
    done < "$dir/suite.txt"
    sources+=(test/framework/bms_test.c "$dir"/*.c)
    OBJECTS=()
    for src in "${sources[@]}"; do
        compile "$src" "$out" "-I$dir" "${flags[@]}" || return 1
    done
    "$CC" "${OBJECTS[@]}" -o "$out/$suite.exe" -lm
}

if [ "${#selected[@]}" -eq 0 ]; then
    full=1
    for dir in test/suites/*/; do
        dir="${dir%/}"
        selected+=("${dir##*/}")
    done
else
    full=0
fi

mkdir -p "$BUILD"
status=0
CHECK_TEXT=""

if [ "$mode" = check ] || { [ "$mode" = run ] && [ "$full" -eq 1 ]; }; then
    check_production || status=1
    [ "$mode" = check ] && exit $status
fi

total=0
passed=0
broken=()
body="$BUILD/_rapor_govde.$$.md"
summary="$BUILD/_rapor_ozet.$$.md"
: > "$body"
: > "$summary"

# Katman sırası: common, bsp, sürücü, app, sistem
ordered=()
for prefix in common bsp drv app sys; do
    for suite in "${selected[@]}"; do
        [[ "$suite" == "$prefix"* ]] && ordered+=("$suite")
    done
done
for suite in "${selected[@]}"; do
    [[ " ${ordered[*]} " == *" $suite "* ]] || ordered+=("$suite")
done

for suite in "${ordered[@]}"; do
    [ "$mode" = run ] && { echo; echo "== $suite"; }
    if ! build_suite "$suite"; then
        echo "[DERLENEMEDİ] $suite"
        broken+=("$suite")
        echo "| $suite | DERLENEMEDİ | - | - |" >> "$summary"
        status=1
        continue
    fi
    exe="$BUILD/$suite/$suite.exe"
    if [ "$mode" = list ]; then
        "$exe" --list
        continue
    fi
    md="$BUILD/$suite/sonuc.md"
    : > "$md"
    "$exe" --md-file "$md" || status=1
    n=$(grep -c '^| T-' "$md")
    p=$(grep -c '| GEÇTİ |$' "$md")
    total=$((total + n))
    passed=$((passed + p))
    echo "| $suite | $n | $p | $((n - p)) |" >> "$summary"
    {
        echo
        echo "## $suite"
        echo
        echo "| ID | Açıklama | Gereksinim / karar | Sonuç |"
        echo "|---|---|---|---|"
        cat "$md"
    } >> "$body"
done

if [ "$mode" = run ]; then
    echo
    echo "TOPLAM: $total testten $passed geçti, $((total - passed)) kaldı, ${#broken[@]} süit derlenemedi"
    if [ "$full" -eq 1 ]; then
        {
            echo "# SIL test raporu"
            echo
            echo "Bu dosyayı \`test/run_tests.sh\` üretir; elle düzenlenmez."
            echo
            echo "- Tarih: $(date '+%Y-%m-%d %H:%M')"
            echo "- Commit: $(git rev-parse --short HEAD 2>/dev/null || echo bilinmiyor)"
            echo "- Derleyici: $("$CC" --version | head -1)"
            echo "- Derleme denetimi: $CHECK_TEXT"
            echo "- **Sonuç: $total testten $passed geçti, $((total - passed)) kaldı, ${#broken[@]} süit derlenemedi**"
            echo
            echo "| Süit | Test | Geçti | Kaldı |"
            echo "|---|---|---|---|"
            cat "$summary"
            cat "$body"
        } > "$REPORT"
        echo "Rapor: $REPORT"
    fi
fi
rm -f "$body" "$summary"
exit $status
