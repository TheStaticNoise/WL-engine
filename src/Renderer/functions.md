# Render functions

All renderers must support those functions

- InitRender(flags)
- WindowOpen(dimensions[2], name, flags)
- DrawPixelsBuf()
- CombineBuf(buf1, buf2, height, width, type, blank) type can be combine 
\ ((buf1[c][i][a] / 2) + (buf2[c][i][a] / 2)) or overlay 
- FlipBuffer(new)
- CloseRender()
-
