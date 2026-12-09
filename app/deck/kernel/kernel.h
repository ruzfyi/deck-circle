#ifndef _kernel_h
#define _kernel_h

#include <circle/actled.h>
#include <circle/koptions.h>
#include <circle/devicenameservice.h>
#include <circle/serial.h>
#include <circle/exceptionhandler.h>
#include <circle/interrupt.h>
#include <circle/timer.h>
#include <circle/logger.h>
#include <circle/types.h>

#include <circle/usb/gadget/usbcdcgadget.h> // expose on ttyACM0
#include <circle/gpiopin.h>
#include <circle/spimaster.h>

#include "media.h"

enum TShutdownMode
{
        ShutdownNone,
        ShutdownHalt,
        ShutdownReboot
};

class CKernel
{
public:
        CKernel (void);
        ~CKernel (void);

        boolean Initialize (void);

        TShutdownMode Run (void);

        
private:
        static void DeviceRemovedHandler (CDevice *pDevice, void *pContext);
//         static void TimerHandler (TKernelTimerHandle hTimer,
//                                   void *pParam, void *pContext);

private:
        CActLED                 m_ActLED;
        CKernelOptions          m_Options;
        CDeviceNameService      m_DeviceNameService;
        CExceptionHandler       m_ExceptionHandler;
        CInterruptSystem        m_Interrupt;
        CTimer                  m_Timer;
        CLogger                 m_Logger;
        
        CSerialDevice           m_Serial;
        CUSBCDCGadget           m_USBGadget;
        CUSBSerialDevice        * volatile m_pSerial;

        CSPIMaster              m_SPIMaster;

        CGPIOPin                m_Encoder1_A;
        CGPIOPin                m_Encoder1_B;
        CGPIOPin                m_Encoder1_SW;

        CGPIOPin                m_Encoder2_A;
        CGPIOPin                m_Encoder2_B;
        CGPIOPin                m_Encoder2_SW;
        
        CGPIOPin                m_Encoder3_A;
        CGPIOPin                m_Encoder3_B;
        CGPIOPin                m_Encoder3_SW;

        boolean                 m_bUSBGadgetOK;

        Media                   m_Media;
};

#endif