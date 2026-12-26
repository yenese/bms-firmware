/** @file test_prot_adc.c
 *
 * @brief protection.c ADC yolu: I2t kovası (sayım, kesme, silme, dt sınırı, .noinit saklama), anlık aşırı akım,
 * ADC verisi arızası ve şönt farkı. Kovayı okumak ve bozmak için protection.c bu dosyaya dahil edilir.
 *
 * PC'de sınanamayan, kartta sınanacaklar (docs/KART_TESTLERI.md): 42 (I2t ve 100 A), 43 (SHUNT_OPEN ve sahte
 * tetikleme), 44 (ADC durunca arıza), 76 (.noinit kovanın reset'te korunması), 38 ve 39 (akım yolu doyması, Katman 2).
 */

#include <string.h>

#include "bms_test.h"
#include "bms/app/protection/protection.c"

#define T0      1000U
#define A2S(x)  ((int64_t)(x) * INT64_C(1000000000))

static meas_adc_t    adc;
static meas_bq_t     bq;
static prot_faults_t faults;
static uint32_t      now;

BMS_TEST_SETUP()
{
    protection_init(false);
    memset(&adc, 0, sizeof(adc));
    memset(&bq, 0, sizeof(bq));
    faults = 0U;
    now = T0;
}

static prot_faults_t sample(uint32_t time_ms, int32_t avg_ma, int32_t raw_ma)
{
    adc.valid = true;
    adc.time_ms = time_ms;
    adc.current_avg_ma = avg_ma;
    adc.current_ma = raw_ma;
    protection_adc_step(&adc, &bq, &faults);
    return faults;
}

static prot_faults_t bad(uint32_t time_ms)
{
    meas_adc_t invalid;

    memset(&invalid, 0, sizeof(invalid));
    invalid.time_ms = time_ms;
    protection_adc_step(&invalid, &bq, &faults);
    return faults;
}

static void load(int32_t deschg_ma, uint32_t ms)
{
    uint32_t i;

    for (i = 0U; i < ms; i++)
    {
        now++;
        (void)sample(now, -deschg_ma, 0);
    }
}

static void start(void)
{
    (void)sample(now, 0, 0);
}

static uint32_t trip_time_ms(int32_t deschg_ma, uint32_t limit_ms)
{
    uint32_t i;

    protection_init(false);
    now = T0;
    start();
    for (i = 1U; i <= limit_ms; i++)
    {
        load(deschg_ma, 1U);
        if ((faults & PROT_I2T) != 0U)
        {
            return i;
        }
    }
    return 0U;
}

static void bq_current(int32_t ma)
{
    bq.valid = true;
    bq.current_ma = ma;
}

BMS_TEST(p041, "T-APP-PROT-041", "I2t eşikleri karardaki sayılardır: 50 A sürekli, 75 000 A2s kesme, yarısında silme, dt en çok 10 ms", "REQ-PRT-010, K-15, K-26")
{
    CHECK_EQ_INT(LIM_I2T_CONTINUOUS_MA, 50000);
    CHECK_EQ_INT(LIM_I2T_TRIP_MA2_MS, A2S(75000));
    CHECK_EQ_INT(LIM_I2T_CLEAR_MA2_MS, A2S(37500));
    CHECK_EQ_UINT(LIM_I2T_MAX_DT_MS, 10U);
}

BMS_TEST(p042, "T-APP-PROT-042", "İlk ADC örneği süre saymaz, kovaya bir şey eklemez", "K-26")
{
    (void)sample(T0, -90000, 0);

    CHECK_EQ_INT(i2t.heat, 0);
}

BMS_TEST(p043, "T-APP-PROT-043", "100 A'de kova 9999 ms'de dolmaz, 10 000 ms'de I2T kurulur", "REQ-PRT-010, K-15")
{
    start();
    load(100000, 9999U);
    CHECK_EQ_UINT(faults, 0U);
    load(100000, 1U);
    CHECK_EQ_UINT(faults, PROT_I2T);
}

BMS_TEST(p044, "T-APP-PROT-044", "84 A yaklaşık 16,5 s'de (16 462 ms) keser", "REQ-PRT-010, K-15")
{
    CHECK_EQ_UINT(trip_time_ms(84000, 30000U), 16462U);
}

BMS_TEST(p045, "T-APP-PROT-045", "75 A x 15 s darbe kesmez, kova 46 875 A2s olur", "REQ-PRT-010, K-15")
{
    start();
    load(75000, 15000U);

    CHECK_EQ_UINT(faults, 0U);
    CHECK_EQ_INT(i2t.heat, A2S(46875));
}

BMS_TEST(p046, "T-APP-PROT-046", "60, 70, 80 ve 90 A kesme süreleri karar tablosundaki değerlerdir (68, 31, 19, 13 s)", "REQ-PRT-010, K-15")
{
    CHECK_EQ_UINT(trip_time_ms(60000, 80000U), 68182U);
    CHECK_EQ_UINT(trip_time_ms(70000, 80000U), 31250U);
    CHECK_EQ_UINT(trip_time_ms(80000, 80000U), 19231U);
    CHECK_EQ_UINT(trip_time_ms(90000, 80000U), 13393U);
}

BMS_TEST(p047, "T-APP-PROT-047", "51-99 A arasında her akımda kesme, hücre sınırından (119 000 A2s) önce gelir", "REQ-PRT-010, REQ-PRT-014, K-15")
{
    int32_t amps;

    for (amps = 51; amps <= 99; amps += 4)
    {
        double   cell_limit_ms = 119000.0 * 1000.0 / ((double)amps * amps - 2500.0);
        uint32_t t = trip_time_ms(amps * 1000, 1300000U);

        CHECK(t != 0U);
        CHECK((double)t < cell_limit_ms);
    }
}

BMS_TEST(p048, "T-APP-PROT-048", "Tam 50 A'de kova ne artar ne azalır, 49,999 A'de azalır", "REQ-PRT-010, K-26")
{
    int64_t before;

    start();
    load(80000, 1000U);
    before = i2t.heat;
    load(50000, 100000U);
    CHECK_EQ_INT(i2t.heat, before);
    load(49999, 1U);
    CHECK(i2t.heat < before);
}

BMS_TEST(p049, "T-APP-PROT-049", "Kova 0'ın altına inmez: uzun soğumadan sonra 100 A yine tam 10 s'de keser", "REQ-PRT-010, K-26")
{
    start();
    load(0, 60000U);
    CHECK_EQ_INT(i2t.heat, 0);
    load(100000, 9999U);
    CHECK_EQ_UINT(faults, 0U);
    load(100000, 1U);
    CHECK_EQ_UINT(faults, PROT_I2T);
}

BMS_TEST(p050, "T-APP-PROT-050", "Kova kesme değerinde tavanlanır: 30 s 100 A sonrası 75 000 A2s'de kalır", "REQ-PRT-010, K-26")
{
    start();
    load(100000, 30000U);

    CHECK_EQ_INT(i2t.heat, A2S(75000));
}

BMS_TEST(p051, "T-APP-PROT-051", "0 A'de kova tam yarıdayken I2T sürer (15 000 ms), 1 ms sonra kalkar", "REQ-PRT-010, K-26")
{
    start();
    load(100000, 10000U);
    load(0, 15000U);
    CHECK_EQ_INT(i2t.heat, A2S(37500));
    CHECK_EQ_UINT(faults, PROT_I2T);
    load(0, 1U);
    CHECK_EQ_UINT(faults, 0U);
}

BMS_TEST(p052, "T-APP-PROT-052", "I2T kalktıktan sonra kova kesmenin altındayken yeniden kurulmaz, dolunca kurulur", "REQ-PRT-010, K-26")
{
    start();
    load(100000, 10000U);
    load(0, 15001U);
    load(100000, 4999U);
    CHECK_EQ_UINT(faults, 0U);
    load(100000, 10U);
    CHECK_EQ_UINT(faults, PROT_I2T);
}

BMS_TEST(p053, "T-APP-PROT-053", "Şarj yönündeki (+) akım kovayı doldurmaz, soğuma gibi sayılır", "REQ-PRT-010, K-25")
{
    start();
    load(100000, 5000U);
    load(-200000, 20000U);

    CHECK_EQ_INT(i2t.heat, 0);
    CHECK_EQ_UINT(faults, 0U);
}

BMS_TEST(p054, "T-APP-PROT-054", "I2t ortalama akımı kullanır: ham 0 A, ortalama 100 A ise kova dolar", "REQ-PRT-010, K-29")
{
    start();
    load(100000, 1000U);

    CHECK_EQ_INT(i2t.heat, A2S(7500));
}

BMS_TEST(p055, "T-APP-PROT-055", "I2t ham akıma bakmaz: ham 90 A, ortalama 0 A ise kova boş kalır", "REQ-PRT-010, K-29")
{
    uint32_t i;

    for (i = 0U; i < 20000U; i++)
    {
        (void)sample(T0 + i, 0, -90000);
    }

    CHECK_EQ_INT(i2t.heat, 0);
}

BMS_TEST(p056, "T-APP-PROT-056", "Örnekler arası 1000 ms olsa da en çok 10 ms sayılır: 100 A'de 1000 örnekte keser", "REQ-PRT-010, K-26")
{
    uint32_t i;

    (void)sample(T0, -100000, 0);
    for (i = 1U; i <= 999U; i++)
    {
        (void)sample(T0 + (i * 1000U), -100000, 0);
    }
    CHECK_EQ_UINT(faults, 0U);
    (void)sample(T0 + 1000000U, -100000, 0);
    CHECK_EQ_UINT(faults, PROT_I2T);
}

BMS_TEST(p057, "T-APP-PROT-057", "10 ms aralıklı örnekler eksiksiz sayılır, 11 ms aralık 10 ms sayılır", "K-26")
{
    (void)sample(T0, -100000, 0);
    (void)sample(T0 + 10U, -100000, 0);
    CHECK_EQ_INT(i2t.heat, A2S(75));
    (void)sample(T0 + 21U, -100000, 0);
    CHECK_EQ_INT(i2t.heat, A2S(150));
}

BMS_TEST(p058, "T-APP-PROT-058", "Aynı zaman damgalı ikinci örnek kovaya ekleme yapmaz", "K-26")
{
    (void)sample(T0, -100000, 0);
    (void)sample(T0 + 1U, -100000, 0);
    (void)sample(T0 + 1U, -100000, 0);

    CHECK_EQ_INT(i2t.heat, 7500000000LL);
}

BMS_TEST(p059, "T-APP-PROT-059", "Zaman uint32 taşarken fark doğru sayılır", "K-26, altyapı")
{
    (void)sample(0xFFFFFFFEU, -100000, 0);
    (void)sample(3U, -100000, 0);

    CHECK_EQ_INT(i2t.heat, 5 * 7500000000LL);
}

BMS_TEST(p060, "T-APP-PROT-060", "Geçersiz ADC turlarında kova ve kurulu I2T değişmez", "REQ-PRT-010, REQ-PRT-012, K-26")
{
    start();
    load(100000, 10000U);
    (void)bad(now + 50U);
    (void)bad(now + 99U);

    CHECK_EQ_INT(i2t.heat, A2S(75000));
    CHECK_EQ_UINT(faults, PROT_I2T);
}

BMS_TEST(p061, "T-APP-PROT-061", "Aşırı büyük akım değeri (INT32_MIN) taşma yapmadan kovayı tavana getirir", "REQ-SW-025, K-25")
{
    (void)sample(T0, INT32_MIN, 0);
    (void)sample(T0 + 1U, INT32_MIN, 0);

    CHECK_EQ_INT(i2t.heat, A2S(75000));
    CHECK_EQ_UINT(faults, PROT_I2T);
}

BMS_TEST(p062, "T-APP-PROT-062", "Sıcak reset (keep_i2t) kovayı korur: 5 s + 5 s 100 A sonunda keser", "REQ-PRT-010, REQ-SW-024, K-29")
{
    start();
    load(100000, 5000U);
    protection_init(true);
    CHECK_EQ_INT(i2t.heat, A2S(37500));
    start();
    load(100000, 4999U);
    CHECK_EQ_UINT(faults, 0U);
    load(100000, 1U);
    CHECK_EQ_UINT(faults, PROT_I2T);
}

BMS_TEST(p063, "T-APP-PROT-063", "Güç açılışı (keep_i2t false) kovayı ve kurulu I2T'yi siler", "REQ-SW (başlangıç durumu), K-29")
{
    start();
    load(100000, 10000U);
    protection_init(false);
    start();

    CHECK_EQ_INT(i2t.heat, 0);
    CHECK_EQ_UINT(faults, 0U);
}

BMS_TEST(p064, "T-APP-PROT-064", "Sıcak reset'te kurulu I2T ilk adımda (ADC geçersiz olsa da) geri bildirilir", "REQ-PRT-010, K-29")
{
    start();
    load(100000, 10000U);
    protection_init(true);

    CHECK_EQ_UINT(bad(5000U), PROT_I2T);
}

BMS_TEST(p065, "T-APP-PROT-065", "Sıcak reset'ten sonra geri yüklenen I2T yine kovanın yarısının altında kalkar", "REQ-PRT-010, K-29")
{
    start();
    load(100000, 10000U);
    load(0, 10000U);
    protection_init(true);
    start();
    CHECK_EQ_UINT(faults, PROT_I2T);
    load(0, 5000U);
    CHECK_EQ_UINT(faults, PROT_I2T);
    load(0, 1U);
    CHECK_EQ_UINT(faults, 0U);
}

BMS_TEST(p066, "T-APP-PROT-066", "Yarı ile kesme arasındaki kova, I2T kurulu değilken reset sonrası bit üretmez", "K-29")
{
    start();
    load(100000, 7000U);
    protection_init(true);
    start();

    CHECK_EQ_INT(i2t.heat, A2S(52500));
    CHECK_EQ_UINT(faults, 0U);
}

BMS_TEST(p067, "T-APP-PROT-067", "Kovada tek bit bozulursa (doğrulama değeri tutmaz) kova sıfırdan başlar", "REQ-SW-024, K-29")
{
    start();
    load(100000, 5000U);
    i2t.heat ^= INT64_C(1) << 7;
    protection_init(true);

    CHECK_EQ_INT(i2t.heat, 0);
    CHECK_EQ_UINT(i2t.tripped, 0U);
}

BMS_TEST(p068, "T-APP-PROT-068", "Doğrulama alanı ya da tripped bozulursa kova sıfırdan başlar", "REQ-SW-024, K-29")
{
    start();
    load(100000, 5000U);
    i2t.check ^= 1U;
    protection_init(true);
    CHECK_EQ_INT(i2t.heat, 0);

    now = T0;
    start();
    load(100000, 5000U);
    i2t.tripped = 1U;
    protection_init(true);
    CHECK_EQ_INT(i2t.heat, 0);
}

BMS_TEST(p069, "T-APP-PROT-069", "Doğrulama değeri tutsa da aralık dışı kova ya da tripped değeri reddedilir", "REQ-SW-024, REQ-SW-025, K-29")
{
    i2t.heat = -1;
    i2t.tripped = 0U;
    i2t.check = i2t_check();
    protection_init(true);
    CHECK_EQ_INT(i2t.heat, 0);

    i2t.heat = A2S(75000) + 1;
    i2t.check = i2t_check();
    protection_init(true);
    CHECK_EQ_INT(i2t.heat, 0);

    i2t.heat = 5;
    i2t.tripped = 2U;
    i2t.check = i2t_check();
    protection_init(true);
    CHECK_EQ_INT(i2t.heat, 0);
    CHECK_EQ_UINT(i2t.tripped, 0U);
}

BMS_TEST(p070, "T-APP-PROT-070", "Sınır değerler (kova tam 75 000 A2s, tripped 1) sıcak reset'te kabul edilir", "K-29")
{
    i2t.heat = A2S(75000);
    i2t.tripped = 1U;
    i2t.check = i2t_check();
    protection_init(true);

    CHECK_EQ_INT(i2t.heat, A2S(75000));
    CHECK_EQ_UINT(bad(T0), PROT_I2T);
}

BMS_TEST(p071, "T-APP-PROT-071", "Anlık aşırı akım: ham 100 A tek örnekte kurulmaz, 1 ms sonraki ikinci örnekte kurulur", "REQ-PRT-006, K-15, K-26")
{
    CHECK_EQ_UINT(sample(T0, 0, -100000), 0U);
    CHECK_EQ_UINT(sample(T0 + 1U, 0, -100000), PROT_OC_INST);
}

BMS_TEST(p072, "T-APP-PROT-072", "Ham 99,999 A sürekli aksa da OC_INST kurulmaz", "REQ-PRT-006, K-15")
{
    uint32_t i;

    for (i = 0U; i < 1000U; i++)
    {
        CHECK_EQ_UINT(sample(T0 + i, 0, -99999), 0U);
    }
}

BMS_TEST(p073, "T-APP-PROT-073", "OC_INST akım 99,999 A'e inince hemen kalkar", "REQ-PRT-006, K-26")
{
    (void)sample(T0, 0, -120000);
    (void)sample(T0 + 1U, 0, -120000);

    CHECK_EQ_UINT(sample(T0 + 2U, 0, -99999), 0U);
}

BMS_TEST(p074, "T-APP-PROT-074", "Arada 100 A altı örnek varsa (ardışık değil) OC_INST kurulmaz", "K-26")
{
    uint32_t i;

    for (i = 0U; i < 100U; i++)
    {
        CHECK_EQ_UINT(sample(T0 + i, 0, ((i % 2U) == 0U) ? -130000 : -90000), 0U);
    }
}

BMS_TEST(p075, "T-APP-PROT-075", "Anlık kesme ham akıma bakar: ortalama 200 A olsa da ham 0 A ise OC_INST yok", "K-29")
{
    (void)sample(T0, -200000, 0);
    (void)sample(T0 + 1U, -200000, 0);

    CHECK_EQ_UINT(faults & PROT_OC_INST, 0U);
}

BMS_TEST(p076, "T-APP-PROT-076", "Şarj yönünde +150 A anlık aşırı akım sayılmaz", "K-25, K-26")
{
    (void)sample(T0, 0, 150000);

    CHECK_EQ_UINT(sample(T0 + 1U, 0, 150000), 0U);
}

BMS_TEST(p077, "T-APP-PROT-077", "Gerçekçi 120 A basamağında I2t dolmadan önce 1 ms içinde OC_INST kurulur", "REQ-PRT-006, REQ-SW-019, K-26")
{
    (void)sample(T0, -7500, -120000);
    (void)sample(T0 + 1U, -15000, -120000);

    CHECK_EQ_UINT(faults, PROT_OC_INST);
}

BMS_TEST(p078, "T-APP-PROT-078", "1 ms'de bir geçersiz örnek karışan 120 A akımda OC_INST yine kurulur", "REQ-PRT-006, REQ-SW-025, K-26")
{
    uint32_t i;

    for (i = 0U; i < 50U; i++)
    {
        if ((i % 2U) == 0U)
        {
            (void)sample(T0 + i, 0, -120000);
        }
        else
        {
            (void)bad(T0 + i);
        }
    }

    CHECK_EQ_UINT(faults & PROT_OC_INST, PROT_OC_INST);
}

BMS_TEST(p079, "T-APP-PROT-079", "ADC verisi 99 ms geçersizken ADC_FAULT yok, 100 ms'de kurulur", "REQ-PRT-012, K-15, K-26")
{
    (void)bad(T0);
    CHECK_EQ_UINT(bad(T0 + 99U), 0U);
    CHECK_EQ_UINT(bad(T0 + 100U), PROT_ADC_FAULT);
}

BMS_TEST(p080, "T-APP-PROT-080", "Tek geçerli örnek ADC_FAULT'u hemen kaldırır ve 100 ms sayacını sıfırlar", "REQ-PRT-012, K-26")
{
    (void)bad(T0);
    (void)bad(T0 + 100U);
    CHECK_EQ_UINT(sample(T0 + 101U, 0, 0), 0U);
    (void)bad(T0 + 102U);
    CHECK_EQ_UINT(bad(T0 + 201U), 0U);
    CHECK_EQ_UINT(bad(T0 + 202U), PROT_ADC_FAULT);
}

BMS_TEST(p081, "T-APP-PROT-081", "Kurulu OC_INST geçersiz ADC turlarında korunur, ADC_FAULT eklenir", "REQ-PRT-012, K-26")
{
    (void)sample(T0, 0, -120000);
    (void)sample(T0 + 1U, 0, -120000);
    CHECK_EQ_UINT(bad(T0 + 2U), PROT_OC_INST);
    CHECK_EQ_UINT(bad(T0 + 102U), PROT_OC_INST | PROT_ADC_FAULT);
}

BMS_TEST(p082, "T-APP-PROT-082", "Şönt farkı tam 5 A süresiz sürse de SHUNT_OPEN kurulmaz", "REQ-PRT-012, K-28")
{
    bq_current(-15000);
    (void)sample(T0, -10000, 0);
    (void)sample(T0 + 1000U, -10000, 0);

    CHECK_EQ_UINT(faults, 0U);
}

BMS_TEST(p083, "T-APP-PROT-083", "Fark 5,001 A: 99 ms'de yok, 100 ms'de SHUNT_OPEN (iki yönde de)", "REQ-PRT-012, K-28")
{
    bq_current(-15001);
    (void)sample(T0, -10000, 0);
    CHECK_EQ_UINT(sample(T0 + 99U, -10000, 0), 0U);
    CHECK_EQ_UINT(sample(T0 + 100U, -10000, 0), PROT_SHUNT_OPEN);

    protection_init(false);
    bq_current(-10000);
    (void)sample(T0 + 200U, -15001, 0);
    CHECK_EQ_UINT(sample(T0 + 300U, -15001, 0), PROT_SHUNT_OPEN);
}

BMS_TEST(p084, "T-APP-PROT-084", "Fark 5 A'e inince SHUNT_OPEN hemen kalkar ve süre baştan sayılır", "K-28")
{
    bq_current(-20000);
    (void)sample(T0, 0, 0);
    (void)sample(T0 + 100U, 0, 0);
    CHECK_EQ_UINT(sample(T0 + 101U, -15000, 0), 0U);
    (void)sample(T0 + 102U, 0, 0);
    CHECK_EQ_UINT(sample(T0 + 201U, 0, 0), 0U);
    CHECK_EQ_UINT(sample(T0 + 202U, 0, 0), PROT_SHUNT_OPEN);
}

BMS_TEST(p085, "T-APP-PROT-085", "Şarjda (BQ +10 A, ADC 0) şönt farkı sayılmaz", "K-18, K-25")
{
    bq_current(10000);
    (void)sample(T0, 0, 0);

    CHECK_EQ_UINT(sample(T0 + 500U, 0, 0), 0U);
}

BMS_TEST(p086, "T-APP-PROT-086", "Şönt farkı ham değil ortalama akımla hesaplanır", "K-29")
{
    bq_current(-20000);
    (void)sample(T0, -20000, 0);
    CHECK_EQ_UINT(sample(T0 + 200U, -20000, 0), 0U);
    (void)sample(T0 + 201U, 0, -20000);
    CHECK_EQ_UINT(sample(T0 + 301U, 0, -20000), PROT_SHUNT_OPEN);
}

BMS_TEST(p087, "T-APP-PROT-087", "BQ verisi geçersizken şönt kontrolü yeni SHUNT_OPEN üretmez, kurulu biti de silmez", "K-28")
{
    bq_current(-20000);
    bq.valid = false;
    (void)sample(T0, 0, 0);
    CHECK_EQ_UINT(sample(T0 + 500U, 0, 0), 0U);

    bq.valid = true;
    (void)sample(T0 + 501U, 0, 0);
    (void)sample(T0 + 601U, 0, 0);
    bq.valid = false;
    bq.current_ma = 0;
    CHECK_EQ_UINT(sample(T0 + 602U, 0, 0), PROT_SHUNT_OPEN);
    CHECK_EQ_UINT(bad(T0 + 603U), PROT_SHUNT_OPEN);
}

BMS_TEST(p088, "T-APP-PROT-088", "Fark sürerken tek geçersiz BQ verisi 100 ms şönt süresini sıfırlamaz", "REQ-PRT-012, K-26, K-28")
{
    bq_current(-20000);
    (void)sample(T0, 0, 0);
    bq.valid = false;
    (void)sample(T0 + 50U, 0, 0);
    bq.valid = true;
    (void)sample(T0 + 51U, 0, 0);
    (void)sample(T0 + 100U, 0, 0);

    CHECK_EQ_UINT(faults, PROT_SHUNT_OPEN);
}

BMS_TEST(p089, "T-APP-PROT-089", "ADC adımı yalnız ADC bitlerini, BQ adımı yalnız BQ bitlerini yazar", "K-26")
{
    prot_faults_t bq_faults = 0U;

    bq.valid = true;
    bq.cell_mv[0] = 3700U;
    bq.time_ms = T0;
    protection_bq_step(&bq, &bq_faults);
    bq.time_ms = T0 + 1000U;
    protection_bq_step(&bq, &bq_faults);
    (void)sample(T0, 0, -120000);
    (void)sample(T0 + 1U, 0, -120000);

    CHECK_EQ_UINT(faults, PROT_OC_INST);
    CHECK((bq_faults & (PROT_OC_INST | PROT_I2T)) == 0U);
    CHECK((bq_faults & PROT_CELL_OV) != 0U);
}

BMS_TEST(p090, "T-APP-PROT-090", "protection_adc_step herhangi bir NULL parametrede hiçbir şey yapmaz", "REQ-SW-010")
{
    faults = 0x55U;
    adc.valid = true;
    adc.time_ms = T0;
    adc.current_avg_ma = -100000;
    protection_adc_step(NULL, &bq, &faults);
    protection_adc_step(&adc, NULL, &faults);
    protection_adc_step(&adc, &bq, NULL);

    CHECK_EQ_UINT(faults, 0x55U);
    CHECK_EQ_INT(i2t.heat, 0);
}
