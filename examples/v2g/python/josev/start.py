"""usage: start.py <mexido|java> <JosEV main.py> [arguments]

Runs JosEV's charger or car, unmodified, with the chosen EXI codec.
"""

import runpy
import sys

codec, sys.argv = sys.argv[1], sys.argv[2:]
if codec == "mexido":
    import iso15118.shared.exificient_exi_codec as exificient
    import mexido_v2g

    exificient.ExificientEXICodec = mexido_v2g.Codec
runpy.run_path(sys.argv[0], run_name="__main__")
