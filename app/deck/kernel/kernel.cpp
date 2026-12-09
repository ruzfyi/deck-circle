#include "kernel.h"
#include "media.h"
#include <assert.h>

LOGMODULE("KERNEL");

static const int EncoderTable[16] = {
    0, -1, 1, 0,
    1, 0, 0, -1,
    -1, 0, 0, 1,
    0, 1, -1, 0
};

u8 m_LastState_1 = 0b11;
u8 m_LastState_2 = 0b11;
u8 m_LastState_3 = 0b11;

int m_QuarterSteps_1 = 0;
int m_EncoderPos_1 = 0;

int m_QuarterSteps_2 = 0;
int m_EncoderPos_2 = 0;

int m_QuarterSteps_3 = 0;
int m_EncoderPos_3 = 0;

int nPrevPos_1;
int nPrevPos_2;
int nPrevPos_3;

CKernel::CKernel (void)
:
    m_Timer (&m_Interrupt),
    m_Logger (m_Options.GetLogLevel (), &m_Timer),
    m_USBGadget (&m_Interrupt, 0x1117, 0x0008), // Pass a non-zero test USB Vendor ID (0x1234)
    m_pSerial (nullptr),
    m_SPIMaster (10000000, 0, 0, 0),
    m_Encoder1_A (17, GPIOModeInputPullUp),
    m_Encoder1_B (22, GPIOModeInputPullUp),
    m_Encoder1_SW (27, GPIOModeInputPullUp),
    m_Encoder2_A (13, GPIOModeInputPullUp),
    m_Encoder2_B (26, GPIOModeInputPullUp),
    m_Encoder2_SW (19, GPIOModeInputPullUp),
    m_Encoder3_A (16, GPIOModeInputPullUp),
    m_Encoder3_B (21, GPIOModeInputPullUp),
    m_Encoder3_SW (20, GPIOModeInputPullUp),
    m_Media ("", 0)
    // m_bUSBGadgetOK (FALSE)
{
    m_ActLED.Blink(5);
}

CKernel::~CKernel (void)
{
}

boolean CKernel::Initialize (void)
{
    boolean bOK = TRUE;

    if (bOK)
    {
        bOK = m_Interrupt.Initialize ();
    }

    if (bOK)
    {
        bOK = m_Timer.Initialize ();
    }

    if (bOK)
    {
        bOK = m_Serial.Initialize (115200);
    }

    if (bOK)
    {
        bOK = m_Logger.Initialize (&m_Serial);
    }

    if (bOK)
    {
        bOK = m_USBGadget.Initialize ();
    }

    if (bOK)
    {
        bOK = m_SPIMaster.Initialize ();
    }

    LOGNOTE ("INIT COMPLETE");

    return bOK;
}

TShutdownMode CKernel::Run (void)
{
    LOGNOTE ("ENTERING VERSION " __DATE__ " " __TIME__ );

    // CDevice *pUSBSerial = nullptr;

    unsigned nLastBlink = m_Timer.GetClockTicks();

    LOGNOTE ("ENTERING PROGRAM");
    while (1) {

        // LOGNOTE ("ATTEMPT GET USB");
        // 1. Poll USB Gadget plug-and-play state if initialized
        if (m_USBGadget.UpdatePlugAndPlay ())
        {
            if (!m_pSerial)
            {
                m_pSerial = static_cast<CUSBSerialDevice *> (
                    CDeviceNameService::Get ()->GetDevice ("utty1", FALSE)
                );
                m_Logger.SetNewTarget (m_pSerial);

                if (m_pSerial)
                {
                    m_pSerial->RegisterRemovedHandler (DeviceRemovedHandler, this);
                    m_pSerial->SetOptions (SERIAL_OPTION_ONLCR);
                }
            }
        }

        // LOGNOTE("ENCODER READ");

        // LOGTRACE ("Passed USB CDC check");

        u8 state1 = (m_Encoder1_B.Read() << 1) | m_Encoder1_A.Read();
        u8 state2 = (m_Encoder2_B.Read() << 1) | m_Encoder2_A.Read();
        u8 state3 = (m_Encoder3_B.Read() << 1) | m_Encoder3_A.Read();
        
        // 2. If a pin changed, look up the direction (+1, -1, or 0)
        if (state1 != m_LastState_1)
        {
            u8 index = (m_LastState_1 << 2) | state1;
            m_QuarterSteps_1 += EncoderTable[index];
            m_LastState_1 = state1;

            // 3. Standard EC11 encoders produce 4 transitions per physical click
            if (m_QuarterSteps_1 >= 4)
            {
                m_EncoderPos_1++;
                m_QuarterSteps_1 = 0;
            }
            else if (m_QuarterSteps_1 <= -4)
            {
                m_EncoderPos_1--;
                m_QuarterSteps_1 = 0;
            }
        }

        if (state2 != m_LastState_2)
        {
            u8 index = (m_LastState_2 << 2) | state2;
            m_QuarterSteps_2 += EncoderTable[index];
            m_LastState_2 = state2;

            if (m_QuarterSteps_2 >= 4)
            {
                m_EncoderPos_2++;
                m_QuarterSteps_2 = 0;
            }
            else if (m_QuarterSteps_2 <= -4)
            {
                m_EncoderPos_2--;
                m_QuarterSteps_2 = 0;
            }
        }

        if (state3 != m_LastState_3)
        {
            u8 index = (m_LastState_3 << 2) | state3;
            m_QuarterSteps_3 += EncoderTable[index];
            m_LastState_3 = state3;

            if (m_QuarterSteps_3 >= 4)
            {
                m_EncoderPos_3++;
                m_QuarterSteps_3 = 0;
            }
            else if (m_QuarterSteps_3 <= -4)
            {
                m_EncoderPos_3--;
                m_QuarterSteps_3 = 0;
            }
        }

        if (m_EncoderPos_1 != nPrevPos_1 ||
            m_EncoderPos_2 != nPrevPos_2 ||
            m_EncoderPos_3 != nPrevPos_3)
        {
            bool updated = false;

            if (m_EncoderPos_1 != nPrevPos_1)
            {
                int diff = m_EncoderPos_1 > nPrevPos_1 ? 5 : -5;
                m_Media.update_vol(1, diff);
                nPrevPos_1 = m_EncoderPos_1;
                updated = true;
            }
            if (m_EncoderPos_2 != nPrevPos_2)
            {
                int diff = m_EncoderPos_2 > nPrevPos_2 ? 5 : -5;
                m_Media.update_vol(2, diff);
                nPrevPos_2 = m_EncoderPos_2;
                updated = true;
            }
            if (m_EncoderPos_3 != nPrevPos_3)
            {
                int diff = m_EncoderPos_3 > nPrevPos_3 ? 5 : -5;
                m_Media.update_vol(3, diff);
                nPrevPos_3 = m_EncoderPos_3;
                updated = true;
            }

            if (updated && m_pSerial)
            {
                CString outString = m_Media.format_packet();
                m_pSerial->Write((const char *)outString, outString.GetLength());
            }
        }

        /*
        // static u8 prevStates = 0xFF;
        // u8 curStates = (state1 << 4) | (state2 << 2) | state3;

        // if (curStates != prevStates)
        // {
        //     LOGNOTE ("Raw 1:%u%u 2:%u%u 3:%u%u | SW:%u%u%u",
        //             (state1 >> 1) & 1, state1 & 1,
        //             (state2 >> 1) & 1, state2 & 1,
        //             (state3 >> 1) & 1, state3 & 1,
        //             m_Encoder1_SW.Read(), m_Encoder2_SW.Read(), m_Encoder3_SW.Read());
        //     prevStates = curStates;
        // }

        // // 3. Read and process incoming commands from UART (m_Serial)
        // u8 RxBuffer[64];
        // int nBytesRead = m_Serial.Read (RxBuffer, sizeof (RxBuffer));
        // if (nBytesRead > 0)
        // {
        //     // Process incoming bytes from UART (e.g., echo back)
        //     m_Serial.Write (RxBuffer, nBytesRead);
        // }

        // // 4. Read and process incoming commands from USB CDC (pUSBSerial)
        // if (pUSBSerial != nullptr)
        // {
        //     nBytesRead = pUSBSerial->Read (RxBuffer, sizeof (RxBuffer));
        //     if (nBytesRead > 0)
        //     {
        //         // Process incoming bytes from PC host app over USB CDC
        //         pUSBSerial->Write (RxBuffer, nBytesRead);
        //     }
        // }
        */
        
        // 5. Non-blocking heartbeat on the onboard ACT LED (every 500 ms)
        unsigned nNow = m_Timer.GetClockTicks();
        if (nNow - nLastBlink >= CLOCKHZ / 2)
        {
            // LOGNOTE ("NowTime is %u", nNow);
            static boolean bLEDOn = FALSE;
            bLEDOn = !bLEDOn;
            if (bLEDOn)
            {
                m_ActLED.On ();
            }
            else
            {
                m_ActLED.Off ();
            }
            nLastBlink = nNow;
        }

        if (m_pSerial)
		{
			char Buffer[256];
			int nResult = m_pSerial->Read (Buffer, sizeof Buffer);
			if (nResult > 0)
			{
                m_Media = Media(Buffer, nResult);
            }
		}
    }

    // Returning ShutdownHalt or ShutdownReboot cleanly stops the kernel if you ever break out
    return ShutdownHalt;
}

void CKernel::DeviceRemovedHandler (CDevice *pDevice, void *pContext)
{
	CKernel *pThis = static_cast<CKernel *> (pContext);
	assert (pThis);

	pThis->m_pSerial = nullptr;

	pThis->m_Logger.SetNewTarget (&pThis->m_Serial);

	LOGDBG ("Device has been detached");
}
