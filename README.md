# wl engine

## status
wip, has very little features, but forward we go!
for now it has a hardcoded showcase of what it can do, 
buggy, no resizes, but works!
test map controls:
w - up
s - down
a - left
d - right
underneath there's insane amount of machinery, which will soon be converted into an engine (check the code pls)

## name meaning
wl engine - "world light engine"

### -- linux only! --

## what is it?

world light engine is a polyglot game engine, focused on code-first development, while also being relatively lightweight.

## why?

because many engines are either:
- locking you into one language
- are absolute giants
- not open-source (we've got too few open source engines on the market)
- not lightweight
and wl engine is made to be none of the above.

## how?

wl engine comms with the game code over pipes, using a bytecode protocol, a
language-specific sdk (feel free to write your own!) you communicate with the 
engine through it, it's a bit slower than direct code (like unity w/ c#, 
or unreal w/ c++) but it is:
- transparent: easy to log, inspect, edit
- isolated: a game bug won't take down the engine (tho, if it crashes, the engine will just restart the service)
- language-agnostic: no strict language requirement

## how to run, download a release, extract the binary, run! (either from terminal or from wherever you like!)

## made

- window opening
- nodes 
- simple loader file
- opengl

## planned

- pipes
- 2d

## ai usage disclosure

as per ysws (you ship we ship) requirements, here's the ai disclosure:
ai was used for information, parts of implementation, and debugging, 
but, most of the implementation was hand written.

## license

mit license, 
copyright (c) 2026 static_noise. 
