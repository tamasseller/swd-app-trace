#include <cstddef>
#include <cstdint>

#ifndef _TRACE_H_
#define _TRACE_H_

template<size_t width> struct UnsignedDecimalFormat { const uintptr_t value; };
template<size_t width> struct SignedDecimalFormat { const intptr_t value; };
template<size_t width> struct HexadecimalFormat { const uintptr_t value; };

template<size_t width = 0> static inline auto dec(unsigned int val) { return UnsignedDecimalFormat<width>{val}; }
template<size_t width = 0> static inline auto dec(unsigned short val) { return UnsignedDecimalFormat<width>{val}; }
template<size_t width = 0> static inline auto dec(unsigned long val) { return UnsignedDecimalFormat<width>{val}; }

template<size_t width = 0> static inline auto dec(int val) { return SignedDecimalFormat<width>{val}; }
template<size_t width = 0> static inline auto dec(short val) { return SignedDecimalFormat<width>{val}; }
template<size_t width = 0> static inline auto dec(long val) { return SignedDecimalFormat<width>{val}; }

template<size_t width = 0> static inline auto hex(int val) { return HexadecimalFormat<width>{(uintptr_t)val}; }
template<size_t width = 0> static inline auto hex(short val) { return HexadecimalFormat<width>{(uintptr_t)val}; }
template<size_t width = 0> static inline auto hex(long val) { return HexadecimalFormat<width>{(uintptr_t)val}; }
template<size_t width = 0> static inline auto hex(const void* val) { return HexadecimalFormat<width>{(uintptr_t)val}; }

template<size_t width = 0> static inline auto hex(unsigned int val) { return HexadecimalFormat<width>{val}; }
template<size_t width = 0> static inline auto hex(unsigned short val) { return HexadecimalFormat<width>{val}; }
template<size_t width = 0> static inline auto hex(unsigned long val) { return HexadecimalFormat<width>{val}; }

class Trace
{
    static void lock();
    static void writeStr(const char *c, size_t length);
    static void writeHex(uintptr_t v, size_t width);
    static void writeDec(uintptr_t v, size_t width);
    static void unLock();

public:

#ifdef ENABLE_TRACE

    inline Trace() { Trace::lock(); }
    inline ~Trace() { Trace::unLock(); }

    inline const Trace& operator<<(const char* const val) const
    {
        for(auto p = val; ; p++)
        {
            if(!*p)
            {
                Trace::writeStr(val, p - val);
                return *this;
            }
        }
    }

    template<size_t width>
    inline const Trace& operator<<(const HexadecimalFormat<width> &f) const
    {
        static_assert(width <= sizeof(uintptr_t) * 2);
        Trace::writeHex(f.value, width);
        return *this;
    }

    template<size_t width>
    inline const Trace& operator<<(const UnsignedDecimalFormat<width> &f) const
    {
        static_assert(width <= sizeof(uintptr_t) * 10 / 4);
        Trace::writeDec(f.value, width);
        return *this;
    }

    template<size_t width>
    inline const Trace& operator<<(const SignedDecimalFormat<width> &f) const
    {
        static_assert(width <= sizeof(uintptr_t) * 10 / 4);

        if(0 <= f.value)
        {
            Trace::writeDec(f.value, width);
        }
        else
        {
            *this << "-";
            Trace::writeDec(-f.value, width);
        }
        
        return *this;
    }

    inline static const Trace info() { return {}; }
    inline static const Trace warn() { return {}; }

#else

    template<class C>
    inline auto &operator<<(C&&) { return *this; }

    static auto info() {
        return Trace{};
    }

    static auto warn() {
        return Trace{};
    }
#endif
};

#endif