// node.h
// Part of WL engine project
// nodes are a flat data storage type. 
// designed to contain data such as text,
// source code for WLBL, wlsdr, sprites,
// models, animations

#pragma once

#include <string>
#include <cstdint>
#include <cstddef>
#include <memory>
#include <cstdlib>
#include <variant>

/* NODE OBJ
 * ! status
 * ! ref
 * ! type
 * ! OID
 * ! NID = VECTOR/ARRAY INDX
 * RES: ARRAY (STORE: unique_ptr)+ REGROW MECHANICS 
 */

namespace WL_engine::nodes {
  enum class object_types:uint8_t {NONE, SOURCE, MODEL, };
  enum class status_info:uint8_t {NONE, VACATED, ALIVE, RESERVED, FREE};
  struct node_object {
    
    status_info status;
    
  };
}
