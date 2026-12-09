#include "media.h"

Media::Media(CString buffer, int length) {
    for (int i = 0; i < 3; i++)
    {
        volume[i] = (u8)-1;
    }

    const char *pStr = (const char *)buffer;

    int pos = 0;

    while (pos < length && pStr[pos] != '\0')
    {
        // Look for the index indicator '['
        if (pStr[pos] == '[')
        {
            pos++;
            
            // Parse the media index (e.g., 1, 2, or 3)
            int slotIdx = 0;
            while (pos < length && pStr[pos] >= '0' && pStr[pos] <= '9') {
                slotIdx = slotIdx * 10 + (pStr[pos] - '0');
                pos++;
            }

            // Expect the comma separating index and volume
            if (pos < length && pStr[pos] == ',') {
                pos++;
                
                // Check if the value is literal 'N' (inactive slot)
                if (pos < length && (pStr[pos] == 'N' || pStr[pos] == 'n')) {
                    if (slotIdx >= 1 && slotIdx <= 3) {
                        volume[slotIdx - 1] = (u8)-1;
                    }
                    // Skip past 'N'
                    pos++;
                } else {
                    // Check for negative sign
                    bool negative = false;
                    if (pos < length && pStr[pos] == '-') {
                        negative = true;
                        pos++;
                    }
                    
                    // Parse the volume number
                    int volVal = 0;
                    while (pos < length && pStr[pos] >= '0' && pStr[pos] <= '9') {
                        volVal = volVal * 10 + (pStr[pos] - '0');
                        pos++;
                    }
                    if (negative) {
                        volVal = -volVal;
                    }

                    // Map 1-based index (1, 2, 3) to 0-based array index (0, 1, 2)
                    if (slotIdx >= 1 && slotIdx <= 3) {
                        volume[slotIdx - 1] = (u8)volVal;
                    }
                }
            }
        }
        pos++;
    }
}

void Media::update_vol(u8 index, int change)
{
    if (index >= 1 && index <= 3)
    {
        // Do not operate on inactive slots marked as -1 (or stored as 255 / unsigned overflow of -1)
        if (this->volume[index - 1] != (u8)-1)
        {
            int newVol = (int)this->volume[index - 1] + change;
            if (newVol < 0) newVol = 0;
            if (newVol > 100) newVol = 100;
            this->volume[index - 1] = (u8)newVol;
        }
    }
}

int Media::get_vol(u8 index) const
{
    if (index >= 1 && index <= 3)
    {
        u8 val = this->volume[index - 1];
        if (val == (u8)-1)
        {
            return -1;
        }
        return (int)val;
    }
    return 0;
}

CString Media::format_packet(void) const
{
    CString s1, s2, s3;
    int v1 = get_vol(1);
    int v2 = get_vol(2);
    int v3 = get_vol(3);

    if (v1 < 0) s1 = "N"; else s1.Format("%d", v1);
    if (v2 < 0) s2 = "N"; else s2.Format("%d", v2);
    if (v3 < 0) s3 = "N"; else s3.Format("%d", v3);

    CString packet;
    packet.Format("[1,%s],[2,%s],[3,%s]\n", (const char *)s1, (const char *)s2, (const char *)s3);
    return packet;
}