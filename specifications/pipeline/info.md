# Pipeline

## Init stages

- start interface (orchestrator)
- init directory
- load engine
- load config
- shader compiler (from .wlsdr to target)
- Spin up needed FFI
- parse WLBL set as main in engine/config
- spin up renderer and output
- spin up input handlers
- run loop
