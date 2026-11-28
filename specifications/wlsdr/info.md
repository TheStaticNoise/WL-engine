# WLSDR - WL engine's shader language (compiled down to needed targets)

its ironic how WL engine starts becoming an infrastructure, and not just a engine...

## syntax

so, the syntax is simple, it is (learn by example)

```wlsdr

takes (a: vec2, brightness: float)
gives (pix: vec4)

exec {
  pix[U a] = vec4(brightness ALL)
}

```

it fully overwrites every pixel with brightness, yeah, U stands for unpack btw
