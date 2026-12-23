# Parts made by others

| What | Where | Licence |
|---|---|---|
| OpenCV frontal-face LBP cascade, turned into C tables | `firmware/common/facedata.h` and the copy in `firmware/10_dimer_plus` | 3-clause BSD, full text below |
| KiCad footprints and 3D models of standard parts (headers, chips, resistors) | `hardware/pcb`, the power board inside `hardware/theodor_bought_parts_and_wires.step`, `archive/v1` | [KiCad libraries](https://www.kicad.org/libraries/license/): CC BY-SA 4.0 with an exception for designs that use them |
| Adafruit ST7735 and GFX libraries | not included, installed by the Arduino IDE | MIT / BSD |
| Pololu 22T track set | not included. The STEP file has plain stand-ins of the same outer size; get the exact model from [pololu.com](https://www.pololu.com) | Pololu's own |

All other models of bought parts were drawn for this project from datasheets and measurements. Product names belong to their owners. This project is not connected to any of them.

## OpenCV cascade notice

Copyright (C) 2000-2008, Intel Corporation, all rights reserved.
Copyright (C) 2009, Willow Garage Inc., all rights reserved.
Third party copyrights are property of their respective owners.

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:

- Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.
- Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided with the distribution.
- The name of the copyright holders may not be used to endorse or promote products derived from this software without specific prior written permission.

This software is provided by the copyright holders and contributors "as is" and any express or implied warranties, including, but not limited to, the implied warranties of merchantability and fitness for a particular purpose are disclaimed. In no event shall the Intel Corporation or contributors be liable for any direct, indirect, incidental, special, exemplary, or consequential damages (including, but not limited to, procurement of substitute goods or services; loss of use, data, or profits; or business interruption) however caused and on any theory of liability, whether in contract, strict liability, or tort (including negligence or otherwise) arising in any way out of the use of this software, even if advised of the possibility of such damage.
