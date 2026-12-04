#pragma once

#include <sys/types.h>
#include <unordered_map>
#include <vector>
#include <array>
#include <iostream>
#include <fstream>

namespace WL_engine::events {
  struct event {
    void (*handler)(ssize_t);
  };

  struct client {
    std::unordered_map<ssize_t, event> events;
  };
  struct data {
    private:
      std::vector<client> clients;
      bool inited = false;
    public:
      ssize_t create_client() {
        clients.emplace_back();
        return clients.size() - 1;
      }
      void set_inited() {inited=true;}
      bool is_inited() {return inited;}
      void broadcast(ssize_t signal) {
        if (!inited) return;
        for (const client& cl : clients) {
          auto e = cl.events.find(signal);
          if (e != cl.events.end()) {
            // hit
            e->second.handler(signal);
          }
        }
      }
      void listen(ssize_t clientID, ssize_t signal, void (*handler)(ssize_t)) {
        if (!inited) return;
        if (clientID > 0 || clientID < clients.size()) {
          clients[clientID].events.insert_or_assign(signal, event{handler});
        }
      }
      void unsubscribe(ssize_t clientID, ssize_t signal) {
        if (!inited) return;
        if (clientID > 0 || clientID < clients.size()) {
          clients[clientID].events.erase(signal);
        }
      }
      int64_t get_id() {
        return clients.size();
      }
  };
  data context;

  static void init() { 
    context = data{};
    context.set_inited();
  }

  class EventClient {
    private: 
      ssize_t clientID;
    public:
      EventClient() {
        clientID = context.create_client();
      }
      inline void subscribe(ssize_t signal, void (*handler)(ssize_t)) {
        context.listen(clientID, signal, handler);
      }
      inline void unsubscribe(ssize_t signal) {
        context.unsubscribe(clientID, signal);
      }
      inline void broadcast(ssize_t signal) {
        context.broadcast(signal);
      }
  };
}
