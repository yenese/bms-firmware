/** @file bms_test.h
 *
 * @brief Küçük SIL test çerçevesi: otomatik kayıt, dosya/süit kurulum kancaları, CHECK makroları.
 *
 * Her test ayrı bir süreçte koşar; modüllerin ve sahtelerin statik durumu her testte sıfırdan başlar.
 * İlk başarısız CHECK testi bitirir (yardımcı fonksiyonların içinden de), diğer testler sürer.
 * Kullanım ve kurallar: test/README.md.
 */

#ifndef BMS_TEST_H
#define BMS_TEST_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef void (*bms_test_fn_t)(void);

typedef struct bms_test_case
{
    const char           *id;
    const char           *description;
    const char           *requirement;
    const char           *file;
    bms_test_fn_t         fn;
    struct bms_test_case *next;
} bms_test_case_t;

void bms_test_register(bms_test_case_t *test);
void bms_test_add_reset(bms_test_fn_t reset);
void bms_test_add_setup(const char *file, bms_test_fn_t setup);

void bms_test_fail(const char *file, int line, const char *format, ...)
    __attribute__((noreturn, format(printf, 3, 4)));

void bms_test_check_int(const char *file, int line, const char *expression, long long actual, long long expected);
void bms_test_check_uint(const char *file, int line, const char *expression, unsigned long long actual,
                         unsigned long long expected);
void bms_test_check_near(const char *file, int line, const char *expression, double actual, double expected,
                         double tolerance);
void bms_test_check_mem(const char *file, int line, const char *expression, const void *actual, const void *expected,
                        size_t length);
void bms_test_check_str(const char *file, int line, const char *expression, const char *actual, const char *expected);
void bms_test_check_contains(const char *file, int line, const char *expression, const char *text, const char *part);

#define BMS_TEST(name, id, description, requirement)                                        \
    static void name(void);                                                                 \
    static bms_test_case_t name##_case = { (id), (description), (requirement), __FILE__,    \
                                           name, NULL };                                    \
    __attribute__((constructor)) static void name##_register(void)                          \
    {                                                                                       \
        bms_test_register(&name##_case);                                                    \
    }                                                                                       \
    static void name(void)

#define BMS_TEST_SETUP()                                                    \
    static void bms_file_setup(void);                                       \
    __attribute__((constructor)) static void bms_file_setup_register(void)  \
    {                                                                       \
        bms_test_add_setup(__FILE__, bms_file_setup);                       \
    }                                                                       \
    static void bms_file_setup(void)

#define BMS_SUITE_SETUP()                                                   \
    static void bms_suite_setup(void);                                      \
    __attribute__((constructor)) static void bms_suite_setup_register(void) \
    {                                                                       \
        bms_test_add_setup(NULL, bms_suite_setup);                          \
    }                                                                       \
    static void bms_suite_setup(void)

#define CHECK(condition)                                                \
    do                                                                  \
    {                                                                   \
        if (!(condition))                                               \
        {                                                               \
            bms_test_fail(__FILE__, __LINE__, "koşul yanlış: %s", #condition); \
        }                                                               \
    } while (0)

#define CHECK_TRUE(condition)  CHECK(condition)

#define CHECK_FALSE(condition)                                                  \
    do                                                                          \
    {                                                                           \
        if (condition)                                                          \
        {                                                                       \
            bms_test_fail(__FILE__, __LINE__, "yanlış olmalıydı: %s", #condition); \
        }                                                                       \
    } while (0)

#define CHECK_EQ_INT(actual, expected)                                                             \
    bms_test_check_int(__FILE__, __LINE__, #actual, (long long)(actual), (long long)(expected))

#define CHECK_EQ_UINT(actual, expected)                                                            \
    bms_test_check_uint(__FILE__, __LINE__, #actual, (unsigned long long)(actual),                 \
                        (unsigned long long)(expected))

#define CHECK_NEAR(actual, expected, tolerance)                                                    \
    bms_test_check_near(__FILE__, __LINE__, #actual, (double)(actual), (double)(expected),         \
                        (double)(tolerance))

#define CHECK_MEM_EQ(actual, expected, length)                                                     \
    bms_test_check_mem(__FILE__, __LINE__, #actual, (actual), (expected), (length))

#define CHECK_STR_EQ(actual, expected)                                                             \
    bms_test_check_str(__FILE__, __LINE__, #actual, (actual), (expected))

#define CHECK_CONTAINS(text, part)                                                                 \
    bms_test_check_contains(__FILE__, __LINE__, #text, (text), (part))

#endif /* BMS_TEST_H */
