#ifndef STRING_BUILDER_H
#define STRING_BUILDER_H

/* Overridable params */

#ifndef SBAPI
    #ifdef __cplusplus
        #define SBAPI inline
    #else
        #define SBAPI
    #endif
#endif

#ifndef SB_ASSERT
    #include <assert.h>
    #define SB_ASSERT assert
#endif

#ifndef SB_REALLOC
    #include <stdlib.h>
    #define SB_REALLOC realloc
#endif

#ifndef SB_FREE
    #include <stdlib.h>
    #define SB_FREE free
#endif /* SB_FREE */

#ifndef SB_INIT_CAP
    #define SB_INIT_CAP 256
#endif

#ifdef SB_WARN_DEPRECATED
    #ifndef SB_DEPRECATED
        #if defined(__GNUC__) || defined(__clang__)
            #define SB_DEPRECATED(message) __attribute__((deprecated(message)))
        #elif defined(_MSC_VER)
            #define SB_DEPRECATED(message) __declspec(deprecated(message))
        #else
            #define SB_DEPRECATED(...)
        #endif
    #endif /* SB_DEPRECATED */
#else
    #define SB_DEPRECATED(...)
#endif /* SB_WARN_DEPRECATED */

#ifdef __cplusplus
    #define SB_DECLTYPE_CAST(T) (decltype(T))
#else
    #define SB_DECLTYPE_CAST(T)
#endif

#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    char* items;
    size_t count;
    size_t capacity;
} String_Builder;

SBAPI int sb_appendf(String_Builder* sb, const char* fmt, ...);
SBAPI void sb_pad_align(String_Builder* sb, size_t size);
SBAPI void sb_free(String_Builder* sb);
SBAPI bool sb_read_entire_file(const char* path, String_Builder* sb);

#ifdef __cplusplus
}
#endif

#define sb_reserve(da, expected_capacity)                                      \
    do {                                                                       \
        if ((expected_capacity) > (da)->capacity) {                            \
            if ((da)->capacity == 0) {                                         \
                (da)->capacity = SB_INIT_CAP;                                  \
            }                                                                  \
            while ((expected_capacity) > (da)->capacity) {                     \
                (da)->capacity *= 2;                                           \
            }                                                                  \
            (da)->items = SB_DECLTYPE_CAST((da)->items) SB_REALLOC(            \
                (da)->items, (da)->capacity * sizeof(*(da)->items));           \
            SB_ASSERT((da)->items != NULL && "Buy more RAM lol");              \
        }                                                                      \
    } while (0)

#define sb_append(da, item)                                                    \
    do {                                                                       \
        sb_reserve((da), (da)->count + 1);                                     \
        (da)->items[(da)->count++] = (item);                                   \
    } while (0)

#define sb_append_many(da, new_items, new_items_count)                         \
    do {                                                                       \
        sb_reserve((da), (da)->count + (new_items_count));                     \
        memcpy((da)->items + (da)->count, (new_items),                         \
               (new_items_count) * sizeof(*(da)->items));                      \
        (da)->count += (new_items_count);                                      \
    } while (0)

#define sb_append_buf(sb, buf, size) sb_append_many(sb, buf, size)

#define sb_append_cstr(sb, cstr)                                               \
    do {                                                                       \
        const char* s = (cstr);                                                \
        size_t n = strlen(s);                                                  \
        sb_append_many(sb, s, n);                                              \
    } while (0)

#define sb_append_null(sb) sb_append_many(sb, "", 1)

#define sb_clear(sb) ((sb)->count = 0)

#ifdef __cplusplus

class StringBuilder {
  private:
    String_Builder sb_;

  public:
    StringBuilder() : sb_{nullptr, 0, 0} {}
    ~StringBuilder() {
        if (sb_.items)
            sb_free(&sb_);
    }
    // Singleton
    StringBuilder(const StringBuilder&) = delete;
    StringBuilder& operator=(const StringBuilder&) = delete;

    StringBuilder(StringBuilder&& other) noexcept : sb_(other.sb_) {
        other.sb_ = {nullptr, 0, 0};
    }

    StringBuilder& operator=(StringBuilder&& other) noexcept {
        if (this != &other) {
            sb_free(&sb_);
            sb_ = other.sb_;
            other.sb_ = {nullptr, 0, 0};
        }
        return *this;
    }

    int appendf(const char* fmt, ...);
    void pad_align(size_t align);

    void append(char ch);
    void append_cstr(const char* cstr);
    void append_buf(const char* buf, size_t size);
    void clear();
    void free();

    const char* c_str();
    const char* data();
    size_t length();
    size_t size();
    size_t capacity();
    bool empty();

    String_Builder* get();
    const String_Builder* get() const;

    bool read_entire_file(const char* path);
};

#endif

#ifdef SB_IMPLEMENTATION

    #include <errno.h>
    #include <stdarg.h>
    #include <stdio.h>
    #include <string.h>

    #define return_defer(value)                                                \
        do {                                                                   \
            result = (value);                                                  \
            goto defer;                                                        \
        } while (0)

    #ifdef __cplusplus
extern "C" {
    #endif

SBAPI int sb_appendf(String_Builder* sb, const char* fmt, ...) {
    va_list args;

    va_start(args, fmt);
    int n = vsnprintf(NULL, 0, fmt, args);
    va_end(args);

    // New cappasity is +1 because of null, but we do not append null into sb,
    // we can append it later with sb_append_null()

    sb_reserve(sb, sb->count + n + 1);
    char* dest = sb->items + sb->count;
    va_start(args, fmt);
    vsnprintf(dest, n + 1, fmt, args);
    va_end(args);
    sb->count += n;
    return n;
}

SBAPI void sb_pad_align(String_Builder* sb, size_t size) {
    SB_ASSERT(size > 0);
    size_t rem = sb->count % size;
    if (rem == 0)
        return;
    for (size_t i = 0; i < size - rem; ++i) {
        sb_append(sb, 0);
    }
}

SBAPI void sb_free(String_Builder* sb) { SB_FREE((sb)->items); }

SBAPI bool sb_read_entire_file(const char* path, String_Builder* sb) {
    bool result = true;

    FILE* f = fopen(path, "rb");
    size_t new_count = 0;

    long long m = 0;

    if (f == NULL)
        return_defer(false);
    if (fseek(f, 0, SEEK_END) < 0)
        return_defer(false);

    m = ftell(f);

    if (m < 0)
        return_defer(false);

    if (fseek(f, 0, SEEK_SET) < 0)
        return_defer(false);

    new_count = sb->count + m;

    if (new_count > sb->capacity) {
        sb->items =
            SB_DECLTYPE_CAST(sb->items) SB_REALLOC(sb->items, new_count);
        SB_ASSERT(sb->items != NULL && "Damm ram expensive huh");
        sb->capacity = new_count;
    }

    fread(sb->items + sb->count, m, 1, f);

    if (ferror(f))
        return_defer(false);
    sb->count = new_count;

defer:
    if (!result)
        printf("ERROR: Could not read file %s: %s", path, strerror(errno));
    if (f)
        fclose(f);
    return result;
}

    #ifdef __cplusplus
}
    #endif

    #ifdef __cplusplus

SBAPI void StringBuilder::append(char ch) { sb_append(&sb_, ch); }

SBAPI void StringBuilder::append_cstr(const char* cstr) {
    sb_append_cstr(&sb_, cstr);
}

SBAPI void StringBuilder::append_buf(const char* buf, size_t size) {
    sb_append_buf(&sb_, buf, size);
}

SBAPI void StringBuilder::clear() { sb_clear(&sb_); }

SBAPI void StringBuilder::free() { sb_free(&sb_); }

// this could leak memory, check if it terminates with null
SBAPI const char* StringBuilder::c_str() {
    sb_append_null(&sb_);
    return sb_.items;
}

SBAPI const char* StringBuilder::data() { return sb_.items; }

SBAPI size_t StringBuilder::length() { return sb_.count; }

SBAPI size_t StringBuilder::size() { return sb_.count; }

SBAPI size_t StringBuilder::capacity() { return sb_.capacity; }

SBAPI bool StringBuilder::empty() { return sb_.count == 0; }

SBAPI String_Builder* StringBuilder::get() { return &sb_; }

SBAPI const String_Builder* StringBuilder::get() const { return &sb_; }

SBAPI int StringBuilder::appendf(const char* fmt, ...) {
    va_list args;

    va_start(args, fmt);
    int n = vsnprintf(NULL, 0, fmt, args);
    va_end(args);

    sb_reserve(&sb_, sb_.count + n + 1);
    char* dest = sb_.items + sb_.count;

    va_start(args, fmt);
    vsnprintf(dest, n + 1, fmt, args);
    va_end(args);

    sb_.count += n;
    return n;
}

SBAPI void StringBuilder::pad_align(size_t align) { sb_pad_align(&sb_, align); }

SBAPI bool StringBuilder::read_entire_file(const char* path) {
    return sb_read_entire_file(path, &sb_);
}

    #endif

    #ifndef SB_STRIP_PREFIX_GUARD_
        #define SB_STRIP_PREFIX_GUARD_
        // NOTE: The name stripping should be part of the header so it's not
        // accidentally included several times. At the same time, it should be
        // at the end of the file so to not create any potential conflicts in
        // the SB_IMPLEMENTATION. The header obviously cannot be at the end of
        // the file because SB_IMPLEMENTATION needs the forward declarations
        // from there. So the solution is to split the header into two parts
        // where the name stripping part is at the end of the file after the
        // SB_IMPLEMENTATION.
        #ifdef SB_STRIP_PREFIX
            #define appendf sb_appendf
        #endif /* SB_STRIP_PREFIX */
    #endif     /* SB_STRIP_PREFIX_GUARD_ */
#endif         /* SB_IMPLEMENTATION */

#endif // STRING_BUILDER_H
