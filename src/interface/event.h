#pragma once

#include <sys/types.h>
namespace WL_engine::defines {
  enum class events: ssize_t {
    resize,
    fbResize,
    tick,
    init,
    window_close,
    abort,
    shutdown, 
    redraw,
    lifearray_recomp,
  };
  inline ssize_t signal(events e) {return static_cast<ssize_t>(e);}
  inline events from(ssize_t signal) {return static_cast<events>(signal);}
}
