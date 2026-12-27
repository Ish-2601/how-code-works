# Packs sounds/*.wav into sounds.js, so the page can load them without a web server
#   py tools/sounds.py
import base64
import pathlib

site = pathlib.Path(__file__).resolve().parent.parent
with open(site / 'sounds.js', 'w', newline='\n') as out:
    out.write('soundFiles = {\n')
    for file in sorted((site / 'sounds').glob('*.wav')):
        out.write(f'  {file.stem}: "{base64.b64encode(file.read_bytes()).decode()}",\n')
    out.write('};\n')
