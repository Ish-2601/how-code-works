# How Code Works

You type some words and a metal box does what they say. But nothing inside that box can read. So what's going on?

This is a web page you play through to find out. You start on a planet with only fire, water and rock, make a switch, teach switches to add, build a tiny computer, and end up building a compiler for it. It takes about 12 minutes and you don't need to know any code.

![The planet from part 1](art/thumbnail.png)

**Play it here: https://ish-2601.github.io/how-code-works/**

## Running it yourself

Download the folder and open `index.html`. There's nothing to install.

## The parts

0. **Introduction** - compile a line of code and run it
1. **The planet** - mix fire, water and rock until you get a switch
2. **Switches** - wire two switches three different ways
3. **Adding** - find the gates that can add
4. **The machine** - use switches to change a number
5. **Programs** - put the settings in a list and let it run
6. **The first compiler** - turn letters into switches
7. **Who compiled the compiler?** - keep asking until you get back to a person

There's a bonus at the end where you write your own programs for the machine.

## Building

The page is C++ compiled to WebAssembly with [Emscripten](https://emscripten.org). `site.js` is the built version, so you only need this if you change something in `src/`.

1. Install Emscripten. The scripts look for it in `C:\Projects\emsdk`, so change the `set EMSDK=` line in `build.bat` and `test.bat` if yours is somewhere else.
2. Run `test.bat` to check the machine and the compiler.
3. Run `build.bat` to make a new `site.js`.

Most of the words are in `index.html` and the styles are in `style.css`. For those you just refresh the page.

## Files

- `src/` - `part0` to `part7` are the parts, `machine.cpp` is the computer and `compiler.cpp` is its compiler
- `art/` - pixel art, 16 colors
- `sounds/` - the recordings, `sounds.js` is all of them packed together
- `tests/` - tests for the machine and the compiler
- `tools/` - `pixels.py` draws the art, `sounds.py` packs the sounds, `serve.py` is a small server for testing

## Credits

Fonts are [Recursive](https://www.recursive.design/) by Arrow Type and [Pixelify Sans](https://fonts.google.com/specimen/Pixelify+Sans) by Stefie Justprince, both under the [SIL Open Font License](https://openfontlicense.org/).

`site.js` has some of Emscripten's own code in it, which is under the [MIT license](https://github.com/emscripten-core/emscripten/blob/main/LICENSE).

Sounds are [single key presses](https://opengameart.org/content/single-key-press-sounds) by eklee and qubodup ([CC BY 3.0](https://creativecommons.org/licenses/by/3.0/), trimmed), [an industrial switch](https://bigsoundbank.com/industrial-switch-2-s3062.html) from BigSoundBank (CC0) and marimba notes from [VSCO 2 Community Edition](https://github.com/sgossner/VSCO-2-CE) (CC0).

## License

[MIT](LICENSE)
