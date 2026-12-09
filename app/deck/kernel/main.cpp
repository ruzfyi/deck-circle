#include <circle/startup.h>
#include "kernel.h"

int main (void)
{
        CKernel Kernel;

        if (!Kernel.Initialize() ) {
                halt();
                return EXIT_HALT;
        }

        TShutdownMode shutdownMode = Kernel.Run();

        switch (shutdownMode) {
                case ShutdownReboot:
                        reboot();
                        return EXIT_REBOOT;                
                case ShutdownHalt:
                default:
                        halt();
                        return EXIT_HALT;
        }

        return EXIT_HALT;
}