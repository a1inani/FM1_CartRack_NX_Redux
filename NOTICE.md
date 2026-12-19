# Credits and component notices

CartRack is an independent application. No project-wide open-source license has been chosen. Existing third-party terms remain in effect.

- Firmware list: [The Firmware Hub](https://thefirmwarehub.com) — [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The 2026-12-15 00:29 UTC snapshot was filtered to FM-1 listings, selected fields and download references, and converted to catalog.tsv and manifest.tsv. Maker names and repositories are retained. The catalog license does not grant rights to individual firmware, descriptions or maker artwork. No third-party firmware is distributed here.
- DejaVu Sans Bold. See [full font notice](ports/cartrack/FONT-LICENSE.txt).
- Sean Barrett and contributors, stb_truetype 1.28. The full dual-license notice is at the end of source/stb.h and reproduced below.
- Brad Conte, [crypto-algorithms](https://github.com/B-Con/crypto-algorithms), public-domain SHA-256 implementation with an unsigned shift adjustment.
- Runtime libraries SDL2 and libcurl are provided by the system.
- NX Redux CA bundle: Mozilla's public root certificates, distributed by [certifi](https://github.com/certifi/python-certifi) at commit `bf6a4859116b0cba96673893e394298bbe529b1f`, under the [Mozilla Public License 2.0](https://mozilla.org/MPL/2.0/). The unmodified bundle is `nx-redux/cacert.pem` in the source and `Tools/tg5040/CartRack.pak/cacert.pem` in the NX Redux archive; update it periodically from certifi to incorporate CA changes.

Protocol references include the [M-Bootloader specification](https://github.com/jvitkauskas/m-bootloader/blob/main/docs/SPEC.md) and [Felucca BSP installer](https://github.com/hugelton/felucca-bsp/blob/main/tools/fm1_install.py). Thanks to [FM1 Buddy](https://github.com/konsumer/fm1buddy) and [FM1 Flip](https://github.com/chrisdiana/fm1-flip) for inspiration.

## stb_truetype terms

~~~~
This software is available under 2 licenses -- choose whichever you prefer.
------------------------------------------------------------------------------
ALTERNATIVE A - MIT License
Copyright (c) 2017 Sean Barrett
Permission is hereby granted, free of charge, to any person obtaining a copy of
this software and associated documentation files (the "Software"), to deal in
the Software without restriction, including without limitation the rights to
use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
of the Software, and to permit persons to whom the Software is furnished to do
so, subject to the following conditions:
The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.
THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
------------------------------------------------------------------------------
ALTERNATIVE B - Public Domain (www.unlicense.org)
This is free and unencumbered software released into the public domain.
Anyone is free to copy, modify, publish, use, compile, sell, or distribute this
software, either in source code form or as a compiled binary, for any purpose,
commercial or non-commercial, and by any means.
In jurisdictions that recognize copyright laws, the author or authors of this
software dedicate any and all copyright interest in the software to the public
domain. We make this dedication for the benefit of the public at large and to
the detriment of our heirs and successors. We intend this dedication to be an
overt act of relinquishment in perpetuity of all present and future rights to
this software under copyright law.
THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN
ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION
WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
------------------------------------------------------------------------------
*/
~~~~
