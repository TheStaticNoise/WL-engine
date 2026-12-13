# WL pipe protocol:

```C++
  struct request {
    //   [cmd size - uint32_t] [req id - uint32_t] [cmd type - uint16_t] [cmd action - uint16_t] [reserved - uint32_t] [payload start]
    uint32_t size;
    uint32_t id;
    uint16_t type;
    uint16_t action;
    uint32_t DONT_TOUCH_IDIOT = 0; // 16 bytes
    // uint8_t* payload; from here payload starts
    
  };
  struct response {
    // [cmd size - uint32_t] [req id - uint32_t] [res - uint16_t] [flags - uint16_t] [reserved - uint32_t]
    uint32_t size; // 4
    uint32_t id; // 4
    result res; // 2
    uint16_t flagset; // 2
    uint32_t ALSO_DONT_TOUCH = 0; // 4 
    // uint8_t* payload; // same
  };
```
cmd types:
```C++
enum class cmd_type: uint16_t {
    node, // 1
    rend, // 2
    scene, // 3
    events, // 4 
};
```
flags:
```C++
enum class flags: uint16_t {
    headless, // 1 (aka bit 0)
    err, // 2 (aka bit 1)
};
```

node/1:
- new rect:
- - payload:
- - - [] 
