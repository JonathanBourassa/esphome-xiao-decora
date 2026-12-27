#pragma once
#include "esphome/components/sendspin/sendspin_hub.h"
#include "esphome/components/json/json_util.h"
#include "esphome/core/log.h"
#include "esp_websocket_client.h"
#include "esp_crt_bundle.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "bands.h"
#include <atomic>
#include <mutex>
#include <new>
#include <string>

namespace esphome::decora_visuals {

// All callbacks publish data only. LVGL runs exclusively on the ESPHome loop.
class Visuals : public ::sendspin::VisualizerRoleListener {
 public:
  enum Source { DISABLED, MILK, SPIN };
  enum State { WAITING, LIVE, CONFIG, AUTH, PLAYER, NETWORK, MEMORY };
  struct Snapshot { Bands bands{}; bool beat{}; State state{WAITING}; };
  std::string code;
  void pairing(const std::string &pin) { code=pin; }

  void configure(sendspin_::SendspinHub *hub,const char *server,const char *token) {
    hub_=hub;
    server_=server;
    token_=token;
    using namespace ::sendspin;
    config_.support.buffer_capacity=65536;
    config_.stream.types={VisualizerDataType::SPECTRUM,VisualizerDataType::BEAT};
    config_.stream.rate_max=24;
    config_.stream.spectrum=VisualizerSpectrumConfig{12,VisualizerSpectrumScale::LOG,LOW,HIGH};
    hub_->set_visualizer(this,&config_);
    hub_->set_enabled(false);
  }

  // Keep the display in its Sendspin group across page changes. MilkDrop
  // is an on-demand viewer, without any playback or grouping commands.
  void select(Source source, bool watching, const std::string &player, bool on_cover) {
    cover_.store(on_cover, std::memory_order_relaxed);
    if (source!=source_) {
      source_=source;
      hub_->set_enabled(source==SPIN);
      code.clear();
      clear_spin();
    }
    if (source!=MILK || !watching || player.empty()) {
      cancel_=true;
      if (!running_) retry_=0;
      return;
    }
    if (running_) {
      if (player!=player_) cancel_=true;
      return;
    }
    if (retry_ && int32_t(millis()-retry_)<0 && player==player_) return;
    if (!server_ || strncmp(server_,"wss://",6)!=0 || !server_[6] ||
        strpbrk(server_+6,"/?#@ \r\n") || !token_ || !*token_) {
      state_=CONFIG;
      return;
    }
    player_=player;
    cancel_=false;
    running_=true;
    state_=WAITING;
    // select() runs on the LVGL/ESPHome loop. Keep both MilkDrop tasks
    // on the opposite core, including TLS, the receive callback and FFT.
    const BaseType_t worker_core = configNUMBER_OF_CORES > 1 ? 1 - xPortGetCoreID() : 0;
    if (xTaskCreatePinnedToCore([](void *arg){
          auto *v=static_cast<Visuals *>(arg);
          v->viewer();
          v->retry_=millis()+(v->cancel_ ? 0 : (v->state_==AUTH ? 60000 : 5000));
          v->running_=false;
          vTaskDelete(nullptr);
        },"decora_viz",6144,this,1,nullptr,worker_core)!=pdPASS) {
      running_=false;
      retry_=millis()+5000;
      state_=MEMORY;
    }
  }

  // A busy producer must never delay LVGL touch processing.
  bool try_read(Snapshot &out) {
    std::unique_lock<std::mutex> lock(lock_,std::try_to_lock);
    if (!lock) return false;
    const int64_t now=esp_timer_get_time();
    out={};
    if (source_==SPIN) {
      if (spin_at_ && now-spin_at_<500000) {
        out.bands=spin_;
        out.state=LIVE;
        out.beat=spin_beat_;
      }
      spin_beat_=false;
    } else if (source_==MILK) {
      out.state=state_;
      if (milk_ && running_ && !cancel_ && milk_->synced) {
        auto &m=*milk_;
        m.advance(now);
        if (m.last && now-m.last<500000) {
          out.state=LIVE;
          out.bands=m.current;
          m.beats.take(now+m.offset,out.beat);
        }
      }
    }
    return true;
  }

  void on_spectrum_bins(int64_t, std::span<const uint16_t> values,
                        const ::sendspin::VisualizerSpectrumConfig &) override {
    if (values.empty()) return;
    std::lock_guard<std::mutex> lock(lock_);
    for (unsigned i=0;i<spin_.size();i++) spin_[i]=values[i*values.size()/spin_.size()]>>8;
    spin_at_=esp_timer_get_time();
  }
  void on_beat(int64_t,bool) override {
    std::lock_guard<std::mutex> lock(lock_);
    spin_beat_=true;
  }
  void on_visualizer_stream_clear() override { clear_spin(); }
  void on_visualizer_stream_end() override { clear_spin(); }

 private:
  sendspin_::SendspinHub *hub_{};
  ::sendspin::VisualizerRoleConfig config_{};
  Source source_{DISABLED};
  std::mutex lock_;
  Bands spin_{};
  int64_t spin_at_{};
  bool spin_beat_{};
  void clear_spin() {
    std::lock_guard<std::mutex> lock(lock_);
    spin_at_=0;
    spin_beat_=false;
  }

  std::atomic<bool> cover_{false};
  struct Milk {
    Analyzer fft;
    Timeline<Bands,1024> audio;
    Timeline<bool,256> beats;
    int64_t previous{}, analyzed{}, offset{}, last{}, probe{};
    Bands current{};
    bool synced{};

    void advance(int64_t now) {
      if (audio.take(now+offset,current)) last=now;
    }

    // A startup reply may be delayed behind the relay's initial waveform burst.
    // Retry promptly until synchronized, then resume the normal 15 s cadence.
    bool probe_due(int64_t now) {
      if (probe && now-probe < (synced ? 15000000 : 500000)) return false;
      probe=now;
      return true;
    }
    bool sync(int64_t a,int64_t b,int64_t c,int64_t d) {
      if (a<=0 || a>d || d-a>1000000 || b<=0 || c<b || c>INT64_MAX/4) return false;
      offset=((b-a)+(c-d))/2;
      synced=true;
      return true;
    }
  };
  Milk *milk_{};
  const char *server_{}, *token_{};
  std::string player_;
  uint32_t retry_{};
  int64_t started_{};
  bool first_wave_{}, first_ready_{};
  void milestone(const char *stage) const {
    ESP_LOGD("decora.visuals", "MilkDrop %s after %u ms", stage,
             unsigned((esp_timer_get_time()-started_)/1000));
  }
  std::atomic<bool> running_{false}, cancel_{false}, ended_{false}, authenticated_{false};
  std::atomic<State> state_{WAITING};
  void reset_milk(bool full) {
    std::lock_guard<std::mutex> lock(lock_);
    milk_->audio.clear();
    milk_->beats.clear();
    milk_->previous=milk_->analyzed=milk_->last=0;
    if (full) {
      milk_->synced=false;
      milk_->probe=0;
    }
  }
  void receive(const esp_websocket_event_data_t &event) {
    if (event.payload_offset || event.data_len!=event.payload_len || !event.data_ptr) return;
    const auto *p=reinterpret_cast<const uint8_t *>(event.data_ptr);
    if (event.op_code==1) {
      JsonDocument doc;
      if (deserializeJson(doc,p,event.data_len)) return;
      const char *type=doc["type"] | "";
      if (!strcmp(type,"auth_ok")) {
        authenticated_=true;
        milestone("authenticated");
      }
      else if (!strcmp(type,"error")) {state_=authenticated_ ? PLAYER : AUTH; ended_=true;}
      else if (!strcmp(type,"stream/clear") || !strcmp(type,"stream/end")) reset_milk(false);
      else if (!strcmp(type,"server/time")) {
        auto v=doc["payload"].as<JsonObjectConst>();
        int64_t a=v["client_transmitted"] | int64_t(0), b=v["server_received"] | int64_t(0);
        int64_t c=v["server_transmitted"] | int64_t(0), d=esp_timer_get_time();
        bool first;
        {
          std::lock_guard<std::mutex> lock(lock_);
          first=!milk_->synced;
          if (!milk_->sync(a,b,c,d)) return;
        }
        if (first) milestone("synchronized");
      }
      return;
    }
    if (!authenticated_ || event.op_code!=2 || event.data_len<9) return;
    auto &m=*milk_;
    const int64_t at=timestamp(p+1);
    if (at<=0) return;
    if (*p==17 && event.data_len==10) {
      std::lock_guard<std::mutex> lock(lock_);
      m.beats.push(at,true);
    } else if (*p==22 && event.data_len==1033) {
      if (!first_wave_) {
        first_wave_=true;
        milestone("first waveform");
      }
      const auto gap=at-m.previous;
      m.previous=at;
      if (gap<2500 || gap>130000) { m.analyzed=0; return; }
      // Keep measuring every packet interval for the sample rate. The hidden
      // preview only needs a fresh spectrum every ~80 ms, even during replay.
      if (cover_.load(std::memory_order_relaxed) && m.analyzed && at-m.analyzed<80000) return;
      m.analyzed=at;
      const auto bands=m.fft.analyze(p+9,1024000000.f/gap);
      std::lock_guard<std::mutex> lock(lock_);
      m.audio.push(at,bands);
    }
  }
  static void event(void *ctx,esp_event_base_t,int32_t type,void *data) {
    auto &v=*static_cast<Visuals *>(ctx);
    if (type==WEBSOCKET_EVENT_DATA && !v.cancel_)
      v.receive(*static_cast<esp_websocket_event_data_t *>(data));
    else if (type==WEBSOCKET_EVENT_DISCONNECTED || type==WEBSOCKET_EVENT_FINISH) v.ended_=true;
  }

  bool poll_milk() {
    bool ready, probe;
    {
      std::lock_guard<std::mutex> lock(lock_);
      const auto now=esp_timer_get_time();
      if (milk_->synced && cover_.load(std::memory_order_relaxed)) {
        milk_->advance(now);
        bool discarded=false;
        milk_->beats.take(now+milk_->offset,discarded);
      }
      ready=milk_->last!=0;
      probe=milk_->probe_due(now);
    }
    if (ready && !first_ready_) {
      first_ready_=true;
      milestone("first displayable frame");
    }
    return probe;
  }

  void viewer() {
    // Build the FFT tables outside the UI lock, then publish once.
    if (!milk_) {
      void *p=heap_caps_malloc(sizeof(Milk),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
      if (!p) {state_=MEMORY;return;}
      auto *ready=new(p) Milk();
      std::lock_guard<std::mutex> lock(lock_);
      milk_=ready;
    }
    reset_milk(true);
    if (cancel_) return;
    std::string url=std::string(server_)+"/milkdrop_visualizer?player=";
    constexpr char hex[]="0123456789ABCDEF";
    for (unsigned char c : player_) {
      if (isalnum(c) || c=='_' || c=='.' || c=='-') url+=c;
      else {url+='%';url+=hex[c>>4];url+=hex[c&15];}
    }
    esp_websocket_client_config_t cfg{};
    cfg.uri=url.c_str();
    cfg.crt_bundle_attach=esp_crt_bundle_attach;
    cfg.task_stack=8192;
    cfg.buffer_size=2048;
    cfg.disable_auto_reconnect=true;
    cfg.network_timeout_ms=5000;
    cfg.task_core_id_set=true;
    cfg.task_core_id=xPortGetCoreID();
    // Restore the receiver's pre-0.11.3 priority on its dedicated side
    // of the chip so the initial waveform burst can drain promptly.
    cfg.task_prio=2;
    ended_=false;
    authenticated_=false;
    auto ws=esp_websocket_client_init(&cfg);
    if (!ws) {state_=MEMORY; return;}
    esp_websocket_register_events(ws,WEBSOCKET_EVENT_ANY,event,this);
    bool sent=false;
    started_=esp_timer_get_time();
    first_wave_=first_ready_=false;
    if (esp_websocket_client_start(ws)==ESP_OK) {
      while (!cancel_ && !ended_) {
        if (!authenticated_ && esp_timer_get_time()-started_>11000000) break;
        if (!sent && esp_websocket_client_is_connected(ws)) {
          milestone("connected");
          JsonDocument auth;
          auth["type"]="auth";
          auth["token"]=token_;
          std::string msg;
          serializeJson(auth,msg);
          if (esp_websocket_client_send_text(ws,msg.data(),msg.size(),pdMS_TO_TICKS(500))!=int(msg.size())) break;
          sent=true;
        }
        if (authenticated_ && poll_milk()) {
          const std::string sync="{\"type\":\"client/time\",\"payload\":{\"client_transmitted\":"+
                                 std::to_string(esp_timer_get_time())+"}}";
          if (esp_websocket_client_send_text(ws,sync.data(),sync.size(),pdMS_TO_TICKS(500))!=int(sync.size())) break;
        }
        vTaskDelay(pdMS_TO_TICKS(40));
      }
    }
    esp_websocket_client_destroy(ws);
    reset_milk(true);
    if (state_==WAITING && !cancel_) state_=sent && !authenticated_ ? AUTH : NETWORK;
  }
};
}  // namespace esphome::decora_visuals

#include "music_views.h"
