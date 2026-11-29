# WL engine

## status
WIP

## name meaning
WL engine means World Light Engine

### -- Linux only! --

## what is it?

World Light Engine is a polyglot game engine, focused on code-first development, while also being relatively lightweight.

## why?

Because many engines are either:
A. Locking you into one language
B. Are absolute giants
C. Not open-source (we've got too few open source engines on the market)
D. not lightweight
and WL engine is made to be none of the above.

## how?

WL engine comms with the game code over pipes, using a bytecode protocol, a
language-specific SDK (feel free to write your own!) you communicate with the 
engine through it, it's a bit slower than direct code (like Unity w/ C#, 
or Unreal w/ c++) but it is:
- Transparent: easy to log, inspect, edit
- Isolated: a game bug won't take down the engine (tho, if it crashes, the engine will just restart the service)
- Language-agnostic: no strict language requirement

## planned

- window opening
- opengl
- pipes
- nodes
- 2d

## AI usage disclosure

as per YSWS (you ship we ship) requirements, here's the AI disclosure:
AI was used for information, parts of implementation, and debugging, 
but, most of the implementation was hand written.

## license

MIT license, 
Copyright (c) 2026 static_noise. 
