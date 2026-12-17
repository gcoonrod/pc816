#include "term_settings.h"

namespace term {

const Settings kMacLinux = {
    115200, 8, Parity::None, 1, Flow::RtsCts,
    Decoding::Utf8, false, false, true,
    Layout::Xterm, false, false, false,
    15, 4,  // white on dark blue: a pair the rev 1 bench found readable on composite (text.colours.f4)
    "",
    StatusLine::Off,
};

}  // namespace term
