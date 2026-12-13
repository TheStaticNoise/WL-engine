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
          if (e != cl.events.end() && e->second.handler) {
            // hit
            e->second.handler(signal);
          }
        }
      }
      void listen(ssize_t clientID, ssize_t signal, void (*handler)(ssize_t)) {
        if (!inited) return;
        if (clientID >= 0 && clientID < clients.size()) {
          clients[clientID].events.insert_or_assign(signal, event{handler});
        }
      }
      void unsubscribe(ssize_t clientID, ssize_t signal) {
        if (!inited) return;
        if (clientID >= 0 && clientID < clients.size())  {
          clients[clientID].events.erase(signal);
        }
      }
  };
  data context;
  bool inited = false;
  static void init() { 
    if (!inited) {
      context = data{};
      context.set_inited();
      inited = true;
    }
  }

  class EventClient { // lightweight wrapper, can be copied
    private: 
      ssize_t clientID;
      std::vector<ssize_t> subscribed_signals;
    public:
      EventClient(const EventClient&) = delete;
      EventClient& operator=(const EventClient&) = delete;
      EventClient() {
        clientID = context.create_client();
      }
      inline void subscribe(ssize_t signal, void (*handler)(ssize_t)) {
        context.listen(clientID, signal, handler);
        subscribed_signals.push_back(signal);
      }
      inline void unsubscribe(ssize_t signal) {
        context.unsubscribe(clientID, signal);
        int64_t i = 0;
        for (; i < subscribed_signals.size() && subscribed_signals[i] != signal;i++);
        if (i == subscribed_signals.size()) return;
        subscribed_signals.erase(subscribed_signals.begin() + i);
      }
      inline void broadcast(ssize_t signal) {
        context.broadcast(signal);
      }
      ~EventClient() {
        while (!subscribed_signals.empty()) {
          unsubscribe(subscribed_signals.back());
        }
      }
  };
}
