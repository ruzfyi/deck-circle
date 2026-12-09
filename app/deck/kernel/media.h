#ifndef _media_h
#define _media_h

#include <circle/types.h>
#include <circle/string.h>

class Media
{
    private:
        u8 volume[3];
    
    public:
        Media(CString buffer, int length); // take the string and parse out the values into an array

        void update_vol(u8 index, int change);
        int get_vol(u8 index) const;
        CString format_packet(void) const;
};
#endif