#pragma once
#include <stdint.h>

class pjutil
{
public:
    static void Sleep(uint32_t timeout);
    static uint32_t AtomicExchange(uint32_t * Target, uint32_t Value);
    static bool TerminatedExistingExe();

private:
    pjutil(void);
    pjutil(const pjutil &);
    pjutil & operator=(const pjutil &);
};
