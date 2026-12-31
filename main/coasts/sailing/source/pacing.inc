// Every live voyage reports frame overruns. No per-frame disk writes in
// normal play. A missing display timestamp is not a zero-cost frame.
struct WindowPace {
    double lastPresented=0,lastTarget=0,longest=0;
    unsigned missing=0,skippedTargets=0;
    unsigned lastID=0;
    // Two drawable slots. Keep extra room for delayed presentation handlers.
    std::atomic<double> cpuTime[16]{};
    std::mutex guard;
    void presented(unsigned index,double t,double acquired,double cpu,int active,int goal,bool chart,double target){
        std::lock_guard<std::mutex> lock(guard);
        if(t<=0||t<=lastPresented || (lastPresented && index<=lastID))return;
        unsigned gap=lastPresented?index-lastID:0;
        double targets=lastTarget?(target-lastTarget)*1000.:0.;
        unsigned skipped=gap?unsigned(std::max(0.,std::round(targets*.06)-double(gap))):0;
        missing+=gap?gap-1:0;skippedTargets+=skipped;
        double ms=(t-lastPresented)*1000.;
        if(lastPresented)longest=std::max(longest,ms);
        if(lastPresented && ms>=24.99){
            fprintf(stderr,"FRAME tick=%u screen_ms=%.2f acquire_ms=%.2f cpu_ms=%.2f missing=%u skipped_targets=%u target_ms=%.3f prev_error_ms=%.3f error_ms=%.3f port=%d destination=%d map=%d\n",
                index,ms,acquired,cpu,gap-1,skipped,targets,(lastPresented-lastTarget)*1000.,(t-target)*1000.,active,goal,chart);
        }
        lastTarget=target;lastPresented=t;lastID=index;
    }
};
