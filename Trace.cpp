#include "Trace.h"

#include <cstdint>


/****************************/
/*                          */
/*      OpenOCD config      */
/*                          */
/****************************/

/*

$_TARGETNAME configure -event gdb-flash-write-start {
    rtt stop
}

$_TARGETNAME configure -event semihosting-user-cmd-0x100 {
    set command {rtt}
    set params [arm semihosting_read_user_param]
    eval "$command $params" 
}

init
arm semihosting on

*/

#define TRACE_USE_RTT                   // XXX
#define TRACE_RTT_OPENOCD_INIT          // XXX

#ifndef TRACE_BUFFER_SIZE
#define TRACE_BUFFER_SIZE 1024
#endif

#ifdef ENABLE_TRACE
#ifndef TRACE_USE_RTT

class Semihosting
{
    static constexpr auto bufferSize = TRACE_BUFFER_SIZE;

    char buffer[bufferSize];
    uint32_t idx = 0;

public:
    inline void flush()
    {
        if(this->idx)
        {
            const uint32_t msg[3] = 
            {
                2,
                (uint32_t)this->buffer,
                this->idx
            };

            asm("cpsid i;"
                "mov r0, #5;"
                "mov r1, %[msg];"
                "bkpt #0xab"
                : // no output
                : [msg] "r" (msg)
                : "r0", "r1", "memory");

            this->idx = 0;

            asm("cpsie i" ::: "memory");
        }
    }

    inline bool write(const char *c, size_t length)
    {
        while(length)
        {
            const auto available = Semihosting::bufferSize - idx;
            const auto chunkLen = length < available ? length : available;
            __builtin_memcpy(this->buffer + this->idx, c, chunkLen);
            this->idx += chunkLen;

            if(this->idx < Semihosting::bufferSize)
            {
                break;
            }

            flush();
        }
    }
};

static Semihosting semihosting;

void Trace::writeStr(const char *c, size_t length) const {
    while(!semihosting.write(c, length));
}

void Trace::flush() const {
    semihosting.flush();
}

#else

class alignas(256) Rtt
{
    volatile char id[16] = "real-time-xfer";
    int nUpBuffers = 1;
    int nDownBuffers = 0;
    const char* const name = "up";
    char* const data;
    const uint32_t size = TRACE_BUFFER_SIZE;
    volatile uint32_t wIdx = 0, rIdx = 0;
    uint32_t flag = 0;
    char upBuffer[TRACE_BUFFER_SIZE];

    static void sendTclCommand(const char* const command, const uint32_t len)
    {
        uint32_t msg[2];
        msg[0] = (uint32_t)command;
        msg[1] = len;

        asm
        (
            "ldr r0, =0x100;"
            "mov r1, %[msg];"
            "bkpt #0xab"
            : // no output
            : [msg] "r" (msg)
            : "r0", "r1", "memory"
        );
    }

    template<size_t n>
    static inline void sendTclCommand(const char (&command)[n]) {
        sendTclCommand(command, n);
    }

public:
    inline Rtt(): data(upBuffer) 
    {
#ifdef TRACE_RTT_OPENOCD_INIT
        char setupCommand[] = "setup 0x________ 0x100 real-time-xfer";
        static constexpr const char digits[] = "0123456789abcdef";

        for(unsigned int i = 0; i < 8; i++)
        {
            const auto nibble = ((uintptr_t)this << (i * 4)) >> 28;
            setupCommand[i + 8] = digits[nibble];
        }

        sendTclCommand("stop");
        sendTclCommand(setupCommand);
        sendTclCommand("server start pipe 0");
        sendTclCommand("start");
#endif
    }

    inline void operator()(const char* str, size_t length)
    {
        
        auto wIt = wIdx;

        const char* const end = str + length;
        while(str != end)
        {
            auto newIdx = (wIt + 1);
            if(newIdx == size) newIdx = 0;

            while(rIdx == newIdx);

            data[wIt] = *str++;
            wIt = newIdx;
        }

        wIdx = wIt;
        

    }

    inline void flush() {}
};

static Rtt rtt;

void Trace::writeStr(const char *c, size_t length) {
    rtt(c, length);
}

#endif

void Trace::lock() { 
    asm("cpsid i" ::: "memory"); 
}

void Trace::unLock() { 
    asm("cpsie i" ::: "memory"); 
}

void Trace::writeHex(uintptr_t v, size_t width)
{
    static constexpr const char digits[] = "0123456789abcdef";

    char temp[sizeof(uintptr_t) * 2], *end = temp + sizeof(temp), *p = end;

    do
    {
        *--p = digits[v & 15];
        v >>= 4;
    }
    while(v);

    const auto start = end - width;
    while(start < p)
    {
        *--p = '0';
    }
    
    Trace::writeStr(p, end - p);
}

void Trace::writeDec(uintptr_t v, size_t width)
{
    char temp[sizeof(uintptr_t) * 10 / 4], *end = temp + sizeof(temp), *p = end;

    do
    {
        *--p = '0' + (v % 10);
        v /= 10;
    }
    while(v);

    const auto start = end - width;
    while(start < p)
    {
        *--p = '0';
    }

    Trace::writeStr(p, end - p);
}

#endif