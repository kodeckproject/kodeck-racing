// Included in K3D namespace. Single producer, single persistent worker.
// Worker never calls LovyanGFX, touches game state or modifies shared projection.
#if defined(ARDUINO_ARCH_ESP32) && defined(CONFIG_IDF_TARGET_ESP32S3) && !defined(CONFIG_FREERTOS_UNICORE)
struct RenderWorker {
  SemaphoreHandle_t ready=nullptr, done=nullptr;
  TaskHandle_t task=nullptr;
  void (*job)(void*)=nullptr; void* arg=nullptr;
  bool attempted=false;
  static void entry(void* p){auto& w=*static_cast<RenderWorker*>(p);for(;;){xSemaphoreTake(w.ready,portMAX_DELAY);w.job(w.arg);xSemaphoreGive(w.done);}}
  bool start(){if(task)return true;if(attempted)return false;attempted=true;
    ready=xSemaphoreCreateBinary();done=xSemaphoreCreateBinary();
    if(ready&&done&&xTaskCreatePinnedToCore(entry,"k3d-render",6144,this,1,&task,1-xPortGetCoreID())==pdPASS)return true;
    task=nullptr;if(ready)vSemaphoreDelete(ready);if(done)vSemaphoreDelete(done);ready=done=nullptr;return false;
  }
  template<class Job> bool launch(Job& j){if(!start())return false;arg=&j;job=[](void* p){(*static_cast<Job*>(p))();};xSemaphoreGive(ready);return true;}
  void join(){while(xSemaphoreTake(done,portMAX_DELAY)!=pdTRUE){}}
};
inline RenderWorker& worker(){static RenderWorker w;return w;}
#endif
// Host regression can exercise actual parallelism using std::thread; normal host benchmark is sequential.
// On target, fallback is also sequential if task creation fails.
template<class A,class B> bool runBands(A& a,B& b){
#if defined(ARDUINO_ARCH_ESP32) && defined(CONFIG_IDF_TARGET_ESP32S3) && !defined(CONFIG_FREERTOS_UNICORE)
  auto& w=worker();if(w.launch(b)){a();w.join();return true;}
#elif defined(K3D_TEST_THREADS) && !defined(ARDUINO_ARCH_ESP32)
  std::thread thread([&](){K3Cycle::hostCore()=1-K3Cycle::hostCore();b();});a();thread.join();return true;
#endif
  a();b();return false;
}
