#pragma once

// Only the live window calls this. Prefer native detail. Apple GPUs can
// overlap command buffers, so duration > 8.33 ms alone does not imply
// that the display cannot sustain 120 Hz.
struct FrameBudget49 {
    struct {bool limited=false,emergency=false;} resolution;
    int settled=0,overruns=0,recovery=0;
    bool paced=false;
    int pressure=0,clear=0,over=0,headroom=0;
    int probation61=0, retries61=0;
    // Keep the display link at its native cadence during short bursts.
    // The first reserve is already allocated and warmed. Only sustained
    // pressure at the reserve size warrants a change of presentation rate.
    int reserveAge62=0, spare62=0;
    double lastEnd63=0, lastWait63=0;
    bool gained63=false;
    // Assess two half-windows at the reserve size. A single expensive
    // crest must not erase a full second of spare capacity. No samples
    // cross tier boundaries, a missing timestamp or a backed-up pair.
    int trial64=0, retries64=0;
    struct Recovery64 {
        double work=0, queue=0;
        int ticks=0, late=0;
        bool previous=false;
        bool ready(double gpu,double wait,bool busy,double budget=6.52,double period=8.33){
            if(busy || gpu<=0 || wait>2.4 || gpu>period*1.42){*this={};return false;}
            work+=gpu;queue+=wait;late+=gpu>period;
            if(++ticks<32)return false;
            bool ok=work<32*budget && queue<32*.93 && late<=5;
            bool pair=previous && ok;
            *this={};previous=ok;
            return pair;
        }
    } window64, release65;
    int recoveryTier65=0, cycles65=0;
    // A warm reserve probe, never a direct jump to full-size 120 Hz.
    // At 60 Hz DVFS can keep a nearly idle queue just over one tick.
    // Require a narrow range of completed work with recurring intervals
    // already meeting 120 Hz, and reject a sustained slower clock.
    struct Return70 {
        double work=0.,queued=0.,last=0.;
        int ticks=0,fit=0;
        bool ready(bool eligible,double g,double q,double t){
            if(!eligible || !(t>last) || (last && (t-last<.010 || t-last>.023)) ||
               !(g>0.) || g>=10.35 || q>1.22){
                *this={};return false;
            }
            last=t;work+=g;queued+=q;fit+=g<1000./120.;
            if(++ticks<144)return false;
            bool ok=work<144*8.85 && queued<144*.80 && fit>=14 && g<9.12 && q<.88;
            *this={};return ok;
        }
    } return70;
    // In the paced wide fleet view each frame redraws the mirror and
    // all five light maps. Only the high-refresh route can stagger these
    // jobs. Probe the warm reserve once the queue has been idle for 96
    // native-size completions. A failed return keeps the normal backoff.
    bool fleet73=false;
    struct FleetReturn73 {
        int n=0,fit=0;
        double start=0,last=0,work=0,queue=0;
        bool ready(bool eligible,double g,double q,double t){
            if(!eligible || !(t>last && g>0. && g<11.42 && q>=0 && q<1.23)
               || (n && (t-last<.009 || t-last>.024))){
                *this={};return false;
            }
            if(!n)start=t;
            last=t;work+=g;queue+=q;fit+=g<1000./120.;
            if(++n<96)return false;
            bool probe=t-start>=95./61. && t-start<95./60.+.006 &&
                work<96*9.98 && queue<96*.72 && fit>=3 && g<10.45 && q<.97;
            *this={};return probe;
        }
    } fleetReturn73;
    // A coalesced drawable may have finished well before presentation.
    // Keep the last 24 *real* completions and require an entire interval
    // of slack even on the slowest one. Busy work, cuts, a new cadence
    // or a missing timestamp invalidate the whole observation.
    struct Headroom75 {
        double gpu[24]{},queue[24]{},last=0,work=0,wait=0;
        unsigned samples=0,pos=0;
        bool ready()const{return samples==24 && work<24*7.88 && wait<24*1.16;}
    } lead75;
    // A third drawable covers a short phase slip. Only spend that
    // margin for a completed pair, never more than one fast tick
    // queued and with two full refreshes left before presentation.
    bool fleetView75=false,burst75=false;
    void observe75(double g,double q,bool busy,double end,double target){
        burst75=(fleet73||fleetView75) && !paced && !busy && end>0. &&
                target-end>.018 && target-end<.060 && g>0. && g<11.6 &&
                q>=0. && q<6.0 && g+q<14.7;
        auto &a=lead75;
        if(!fleet73 || busy || paced || !(end>0. && end>a.last && target-end>=.009 &&
           target-end<.060 && g>0. && g<11.5 && q>=0. && q<4.2 && g+q<12.7)
           || (a.last && end-a.last>.0165)){
            a={};return;
        }
        a.work+=g-a.gpu[a.pos];a.wait+=q-a.queue[a.pos];
        a.gpu[a.pos]=g;a.queue[a.pos]=q;a.pos=(a.pos+1)%24;
        if(a.samples<24)++a.samples;
        a.last=end;
    }
    // Fixed native rendering cannot probe a smaller reserve. Allow the
    // link to accelerate on sustained real throughput between 6.93 and
    // 7.5 ms only with a shallow queue, no recent relapse and clean clocks.
    struct NativeReturn79 {
        double last=0,ms=0,wait=0;
        int n=0,late=0;
        bool ready(bool eligible,double g,double q,double t){
            if(!eligible || !(g>0 && g<9.5 && q>=0 && q<1.45 && t>last)
                || (n && (t-last<.010 || t-last>.023))){
                *this={};return false;
            }
            ms+=g;wait+=q;last=t;late+=g>8.33;
            if(++n<96)return false;
            bool ok=ms<96*7.50 && wait<96*.76 && late<=8 && g<8.1 && q<.88;
            *this={};return ok;
        }
    } nativeReturn79;
    int bridge66=0;
    double bridgeEnd66=0.;
    // The rapid path still counts consecutive inexpensive frames.
    // A slower path tolerates isolated long frames, never outstanding
    // buffers. Do not combine different resolutions or clock regimes.
    bool sustained65(int tier,double gpu,double wait,bool busy,double budget,double period,int pairs=1){
        if(tier!=recoveryTier65){reset65();recoveryTier65=tier;}
        if(release65.ready(gpu,wait,busy,budget,period)){
            ++cycles65;
            if(cycles65>=pairs && gpu<period && wait<1.2){
                reset65();return true;
            }
        }else if(!release65.previous)cycles65=0;
        return false;
    }
    void reset65(){nativeReturn79={};fleetReturn73={};return70={};release65={};recoveryTier65=cycles65=bridge66=0;bridgeEnd66=0.;}
    // At 120 Hz one expensive pass often alternates with a cheap one.
    // Treat it as a pair only if *both* buffers have finished, the wait
    // has not grown vs the same phase and the two completions fit in
    // two refreshes. A real backlog must still trip the fast path.
    struct Cadence66 {
        double end[2]{},wait[2]{},priorMs=0.;
        unsigned slot=0;
        bool balanced(double work,double queue,double finish,bool enabled){
            if(!enabled || !(finish>0.) || !(work>0.) || work>10.65 ||
               queue>3.4 || work+queue>11.5){
                *this={};return false;
            }
            double period=finish-end[slot];
            bool pair=end[slot]>0. && finish>end[slot^1] && period>1./85. && period<=1./60.
                && queue<=wait[slot]+.25 && work+priorMs<16.67
                && (work>priorMs+1.25 || priorMs>work+1.25);
            priorMs=work;end[slot]=finish;wait[slot]=queue;slot^=1;
            return pair;
        }
    } cycle66;
    // The GPU may retire a short burst at alternating intervals. Only
    // grant relief if four real completions have reclaimed a full ms,
    // the command queue is shrinking and the latest work still fits.
    // The same phase on an overloaded or stationary queue never wins.
    struct Drain67 {
        double end[4]{},wait[4]{},last=0.;
        unsigned pos=0;
        bool update(bool valid,double now,double queued,double work){
            if(!valid || now<=last){*this={};return false;}
            double span=now-end[pos];
            bool recovered=end[pos]>0. && span>0. && span<4./120.-.001
                       && queued<=3.25 && queued+.8<wait[pos] && work<8.7;
            end[pos]=last=now;wait[pos]=queued;pos=(pos+1)&3;
            return recovered;
        }
    } drain67;
    // Under a sustained GPU clock change the reserve can consistently
    // deliver on time without ever meeting the rapid recovery threshold.
    // Require three consecutive 32-completion windows with slack in both
    // GPU service and the queue. Never carry evidence across tier changes.
    struct Reserve67 {
        double work=0.,wait=0.,last=0.,first=0.;
        int tier=0,frames=0,windows=0;
        bool ready(int stage,double g,double q,double t,bool busy){
            if(!stage || busy || !(g>0) || g>11.7 || q>2.5 || !(t>0)){
                *this={};return false;
            }
            if(tier!=stage || t<=last || t-last>.018){*this={};tier=stage;}
            if(!frames)first=t;
            last=t;work+=g;wait+=q;
            if(++frames<32)return false;
            bool ok=work<32*(stage==1?7.08:7.19) && wait<32*.75 &&
                    work+wait<32*7.76 && last-first<=31./120.+.002;
            windows=ok?windows+1:0;
            work=wait=0.;frames=0;
            return windows>=3 && g<8.3 && q<1.;
        }
    } reserve67;
    // When GPU clocks settle, a completely idle queue can persist on
    // 1440p despite marginally missing the short recovery threshold.
    // Probe only the adjacent 1620p target. Require 128 completed frames
    // with a millisecond of average spare time and no missed callbacks.
    struct Quiet68 {
        int frames=0,late=0,cooldown=0;
        double work=0.,wait=0.,start=0.,last=0.;
        bool ready(bool enabled,double g,double q,double t){
            if(cooldown>0){--cooldown;return false;}
            if(!enabled || !(g>0.) || g>9.6 || q>.72 || !(t>last) ||
               (frames && t-last>.014)){
                *this={};return false;
            }
            last=t;
            if(!frames)start=t;
            work+=g;wait+=q;late+=g>8.33;
            if(++frames<128)return false;
            bool idle=work<128*7.33 && wait<128*.24 && late<6 &&
                      t-start<=127./120.+.002 && g<8.1;
            *this={};
            if(idle)cooldown=480;
            return idle;
        }
    } quiet68;
    // When a wide fleet is on the smallest surface the clock can
    // settle below peak. Count four non-overlapping proof intervals,
    // using the presentation slack of all 96 completed frames.
    struct FleetReserve75 {
        int ticks=0;
        double start=0,work=0,wait=0;
        bool ready(bool allowed,const Headroom75& window,double t){
            if(!allowed || window.samples!=24 || t!=window.last){*this={};return false;}
            if(!ticks)start=t;
            if(++ticks%24)return false;
            if(!window.ready()){*this={};return false;}
            work+=window.work;wait+=window.wait;
            if(ticks<96)return false;
            bool idle=work<96*7.52 && wait<96*.32 &&
                      t-start>95./122. && t-start<95./120.+.004;
            *this={};return idle;
        }
    } fleetReserve75;
    // A long render followed by a short one can queue the short job
    // behind its partner. Count actual service once, then verify that
    // the next pair starts with a shallow queue at the same phase.
    struct Pair72 {
        double last=0.,first=0.,work=0.,wait=0.,prev=0.,initial=0.;
        int tier=0,n=0,swings=0;
        bool ready(int stage,double g,double q,double t){
            if(!stage || !(g>0 && g<10.65 && q>=0 && q<2.8 && g+q<11.35 && t>0)){
                *this={};return false;
            }
            if(tier!=stage || !(t>last) || t-last>.015){
                *this={};tier=stage;
            }
            if(!n){first=t;initial=q;}
            else if(g>prev+1.6 || prev>g+1.6)++swings;
            work+=g;wait+=q;last=t;prev=g;
            if(++n<97)return false;
            bool probe=swings>=85 && work<n*(stage==2?7.46:7.69) && wait<n*1.03
                   && t-first<=96./120.+.0015 && t-first>=96./120.-.006
                   && q<initial+.65 && q<1.95 && g+q<10.9;
            *this={};
            return probe;
        }
    } pair72;
    // Avoid treating the same spill into a following short frame as
    // a second overload. Require eight completed jobs at panel rate
    // with no growth in same-phase queue time. Never mask a busy GPU.
    struct Native72 {
        double finish[8]{},wait[8]{},cost[8]{},sum=0.,last=0.;
        unsigned next=0;
        bool balanced(bool enabled,double g,double q,double t,bool fixedFleet=false){
            if(!enabled || !(g>0 && g<10.65 && q>=0 && q<3.35 && g+q<11.6 && t>last)){
                *this={};return false;
            }
            sum+=g-cost[next];
            double span=t-finish[next];
            bool ok=finish[next]>0 && span>=8./130. && span<=8./120.+.00035 &&
                  q<=wait[next]+.38 &&
                  // During a fleet handoff, a completed interval gets the same
                  // 350 us jitter allowance for work as for elapsed time. The
                  // same-phase queue test still rejects a growing backlog.
                  sum<=(fixedFleet ? 8000./120.+.35 : 8*8.33);
            last=finish[next]=t;wait[next]=q;cost[next]=g;next=(next+1)&7u;
            return ok;
        }
    } native72;
    void sample(double gpuMs,double waitMs,bool twoBusy,bool fast,bool allowScale,double gpuEnd=0){
        // A delayed queue sample can still be large when the GPU is
        // catching up. At the smallest target require two consecutive
        // completions faster than native cadence AND a falling queue.
        // Never infer relief from an unfinished pair or across a tier change.
        bool tryLarger67=reserve67.ready(fast && !paced && allowScale &&
            resolution.limited && reserveAge62>=4?(resolution.emergency?2:1):0,
            gpuMs,waitMs,gpuEnd,twoBusy);
        tryLarger67 |= pair72.ready(fast && allowScale && !paced && !twoBusy &&
           resolution.limited && reserveAge62>=4 ? (resolution.emergency?2:1):0,
           gpuMs,waitMs,gpuEnd);
        bool balanced=cycle66.balanced(gpuMs,waitMs,gpuEnd,
            fast && allowScale && !paced && !resolution.limited && !twoBusy);
        // The fixed 4K fleet path can also distinguish a shallow, stable
        // eight-frame queue from a growing backlog. Do not use it after
        // missed deadlines, missing timestamps or a clock change.
        bool nativeFleet79=(fleet73 || fleetView75) && burst75 && !allowScale;
        balanced |= native72.balanced(fast && (allowScale || nativeFleet79) && !paced && !resolution.limited &&
                         !twoBusy,gpuMs,waitMs,gpuEnd,nativeFleet79);
        bool track=fast && !paced && allowScale && resolution.emergency
                   && reserveAge62>=4 && !twoBusy && gpuEnd>0 && gpuMs>0;
        bool quietStep=quiet68.ready(track && !pressure,gpuMs,waitMs,gpuEnd);
        quietStep |= fleetReserve75.ready(fleet73 && track && !pressure,lead75,gpuEnd);
        bool gained=track && lastEnd63>0 && gpuEnd>lastEnd63 && gpuEnd-lastEnd63<1./120.;
        bool recovered67=drain67.update(track,gpuEnd,waitMs,gpuMs);
        bool draining=gained && gained63 && waitMs<lastWait63;
        lastEnd63=track?gpuEnd:0;
        lastWait63=waitMs;
        gained63=gained;
        if(!fast || paced || !allowScale || !resolution.limited || resolution.emergency)
            window64={};
        if(!fast || (!paced && !resolution.emergency))reset65();
        if(!fast || !allowScale)trial64=retries64=0;
        if(!fast){paced=false;pressure=clear=probation61=retries61=reserveAge62=spare62=0;}
        else if(!paced){
            if(trial64>0 && --trial64==0)retries64=0;
            if(probation61>0 && --probation61==0)retries61=0;
            if(recovered67){pressure=pressure>3?pressure-3:0;}
            else if(draining || balanced){if(pressure>0)--pressure;}
            else if(twoBusy || waitMs>5.)pressure+=2;
            else if(waitMs>1.9 || (gpuMs>9.2 && waitMs>.9))++pressure;
            else if(pressure>0)--pressure;
            // At the last available size a short queue would change the
            // panel rate. Give a completed fleet burst at most ten pressure
            // points, without forgiving any debt or masking a busy pair.
            if((!allowScale || resolution.emergency) && burst75 && !twoBusy &&
               pressure>=(allowScale?7:3) && pressure<10 && waitMs<3.35 &&
               gpuMs+waitMs<11.6)return;
            if(burst75 && pressure>2 && pressure<10 && !twoBusy && allowScale &&
               !resolution.emergency){
                // Let the queue drain, but count every pressure sample.
                if(!resolution.limited)return;
                if(reserveAge62>4 && pressure>=5){++reserveAge62;return;}
            }
            if(allowScale && resolution.limited){
                ++reserveAge62;
                if(reserveAge62<=4){pressure=0;return;}
                // Use the existing smaller colour target as a last short
                // bridge. A change of panel cadence costs an extra tick on
                // some displays. Do that only after all three sizes back up.
                if(resolution.emergency){
                    if(gpuMs>0 && gpuMs<6.3 && waitMs<1.3 && !twoBusy)++recovery;
                    else if(gpuMs>8. || twoBusy || waitMs>2.)recovery=0;
                    else if(recovery>0)--recovery;
                    if(pressure)reset65();
                    if(recovery>=42 || ((tryLarger67 || quietStep) && !pressure) || (pressure==0 && sustained65(1,gpuMs,waitMs,twoBusy,6.18,8.33))){
                        resolution.emergency=false;
                        reserveAge62=spare62=pressure=recovery=0;
                        return;
                    }
                    if(pressure<7)return;
                }else if(pressure>=5){
                    resolution.emergency=true;
                    reserveAge62=spare62=pressure=recovery=0;
                    return;
                }
                // Recover only when the extra pixels fit. Do not oscillate
                // when the load straddles the native refresh budget.
                if(gpuMs>0 && gpuMs<6.05 && waitMs<1.1 && !twoBusy)++spare62;
                else if(gpuMs>7.6 || twoBusy || waitMs>1.9)spare62=0;
                else if(spare62>0)--spare62;
                bool ample=!resolution.emergency && window64.ready(gpuMs,waitMs,twoBusy);
                // After three brief returns to native, keep the longest
                // backoff unless six consecutive 32-frame reserve windows
                // and the latest fleet presentation margins are healthy.
                bool retry79=fleet73 && retries64==3 && reserveAge62>=340 &&
                    reserve67.tier==1 && reserve67.windows>=6 && tryLarger67 &&
                    !pressure && lead75.ready() && lead75.last==gpuEnd;
                if((spare62>=54 || (tryLarger67 && !pressure) || (ample && !pressure && waitMs<1.2 && gpuMs<7.6))
                    && (retry79 || reserveAge62>=(85<<retries64)) && !resolution.emergency){
                    trial64=120;
                    resolution.limited=false;
                    pressure=reserveAge62=spare62=0;
                    return;
                }
                // An in-flight wave can briefly outlive a tier change.
                // Avoid switching the panel clock for a lone delayed pair.
                if(!resolution.emergency)return;
            }else if(allowScale && pressure>=3){
                // Near the limit the short and long passes alternate. A
                // shallow queue can span both passes without threatening
                // the next drawable. Do not react to a single short run.
                // With 24 timely completions, allow a brief native
                // burst only if the queue is already draining. An
                // unfinished pair or growing backlog still trips at 3.
                if(pressure<6 && !twoBusy && lead75.ready() && waitMs<2.7 &&
                   lead75.last==gpuEnd && gpuEnd>0. && gpuMs+waitMs<12.25 &&
                   waitMs<lead75.queue[(lead75.pos+22)%24])return;
                if(pressure<7 && !twoBusy && waitMs<3.35 && gpuMs>0 &&
                   gpuMs<9.1 && gpuMs+waitMs<11.6)return;
                if(trial64 && retries64<3)++retries64;
                trial64=0;
                resolution.limited=true;
                pressure=reserveAge62=spare62=over=headroom=overruns=recovery=0;
                settled=4;
                return;
            }else if(pressure<3)return;
            if(probation61 && retries61<2)++retries61;
            probation61=0; paced=true;
            clear=pressure=over=0;
            return;
        }else{
            // If a return to 120 Hz quickly relapsed, require a longer
            // run of healthy native frames before another attempt.
            bool spare=!resolution.limited && !twoBusy && waitMs<1.7 && gpuMs>0 && gpuMs<6.8;
            if(spare)++clear;
            else if(twoBusy || gpuMs>7.9 || waitMs>3.)clear=0;
            else if(clear>0)--clear;
            // At 60 Hz the GPU can downclock. If full-size frames
            // repeatedly finish within one fast tick with no queue,
            // probe 120 on the already-warm reserve before resuming 4K.
            // Require real timestamps. No probe on fixed-rate screens,
            // while the compositor is holding, or after a rapid relapse.
            bool probe66=allowScale && !resolution.limited && !twoBusy &&
                retries61==0 && gpuEnd>bridgeEnd66 && gpuMs>0. && gpuMs<8.16 &&
                waitMs<.86 && (!bridgeEnd66 || gpuEnd-bridgeEnd66<.021);
            bridgeEnd66=probe66?gpuEnd:0.;
            bridge66=probe66?bridge66+1:0;
            bool near70=return70.ready(allowScale && !resolution.limited &&
                !twoBusy && retries61==0,gpuMs,waitMs,gpuEnd);
            bool wide73=fleetReturn73.ready(fleet73 && allowScale && !resolution.limited &&
                !twoBusy && !retries61,gpuMs,waitMs,gpuEnd);
            if(bridge66>=120 || near70 || wide73){
                reset65();
                resolution.limited=true;
                reserveAge62=spare62=pressure=over=clear=recovery=0;
                probation61=180;
                paced=false;
                return;
            }
            bool stable65=!resolution.limited &&
                sustained65(2,gpuMs,waitMs,twoBusy,6.93,8.33,(2<<retries61)-1);
            bool fixed79=nativeReturn79.ready(fleet73 && !allowScale && !twoBusy &&
                retries61==0 && !resolution.limited,gpuMs,waitMs,gpuEnd);
            if(clear>=(62<<retries61) || stable65 || fixed79){
                reset65();
                paced=false;pressure=clear=spare62=reserveAge62=0;
                probation61=180;
            }
        }
        if(!allowScale || (fast && !paced))return;
        if(!resolution.limited){
            if(gpuMs>13.8)++over;
            else if(over>0)--over;
            if(over>=4){
                resolution.limited=true;
                over=headroom=overruns=recovery=0;
                settled=4; // Ignore timings still coming back from the full-size pass.
            }
        }else{
            if(settled>0){--settled;return;}
            if(resolution.emergency){
                if(gpuMs>0 && gpuMs<11.8 && waitMs<2. && !twoBusy)++recovery;
                else if(gpuMs>14. || twoBusy || waitMs>4.)recovery=0;
                if(recovery>=40 || (fast && sustained65(3,gpuMs,waitMs,twoBusy,10.65,13.6))){
                    resolution.emergency=false;
                    overruns=recovery=headroom=0;
                    settled=4;
                }
                return;
            }
            // Another reduction is warranted only when 60 Hz is itself
            // missing its budget and work is backing up on the GPU.
            if(twoBusy || (waitMs>3. && gpuMs>15.5) || gpuMs>21.)overruns+=2;
            else if(overruns>0)--overruns;
            if(overruns>=7){resolution.emergency=true;headroom=0;return;}
            if(gpuMs>0 && gpuMs<9.5 && !twoBusy)++headroom;
            else if(gpuMs>11. || twoBusy)headroom=0;
            else if(headroom>0)--headroom;
            if(headroom>=60 || (fast && sustained65(4,gpuMs,waitMs,twoBusy,9.05,11.5))){resolution.limited=false;headroom=0;reset65();}
        }
    }
};

// GPU time alone cannot observe a compositor repeatedly coalescing ready
// frames. Count completed presentation callbacks, not submitted drawables.
// A single lost frame, a missed burst, and the initial zero do not downshift.
struct Delivery63 {
    unsigned samples=0, misses=0, bad=0, hold=0, retries=0, good=0;
    unsigned period=0, unshown=0, weak=0;
    // On a healthy GPU, a burst of coalesced drawables should not
    // immediately pin a 120 Hz screen to 60. Give the native link
    // one more frame of scheduling room first. Require a new run of
    // bad receipts before capping, and a quiet interval to disarm.
    bool ahead66=false;
    unsigned clean66=0;
    bool tick(FrameBudget49& b,bool fast,unsigned count,unsigned lost){
        if(!fast){*this={};return false;}
        if(b.paced || hold){ahead66=false;clean66=0;}
        if(hold){
            --hold; b.reset65();
            b.clear=0;
            b.paced=true;
            return false;
        }
        if(b.paced){samples=misses=bad=period=unshown=weak=0;return false;}
        // A compositor can also miss a few frames per half-second
        // indefinitely without ever missing four in a short bin.
        period+=count;
        unshown+=lost;
        if(period>=60){
            weak=(unshown*20>period)?weak+1:0;
            period=unshown=0;
        }
        samples+=count;
        misses+=lost;
        if(ahead66){
            clean66=lost?0:clean66+count;
            if(clean66>=240){ahead66=false;clean66=0;}
        }
        if(samples<24)return false;
        if(!ahead66 && !b.resolution.limited && !b.pressure &&
            (misses*10>=samples || weak>=2)){
            ahead66=true;clean66=0;
            bad=weak=samples=misses=period=unshown=0;
            return false;
        }
        // With spare GPU time a 60 Hz switch doubles
        // the cost of the next missed refresh. Retain display slack
        // for moderate coalescing. True starvation still falls back.
        // A temporary 1620p bridge already took pressure off the GPU.
        // Do not compound it with a second clock change, provided
        // the link had extra room before the bridge and still has
        // measured presentation slack. Never hold on the last tier.
        if(ahead66 && !b.resolution.emergency && !b.pressure && b.lead75.ready()
            && misses*4<=samples && (misses || weak)){
            samples=misses=bad=weak=0;
            return false;
        }
        bool poor=misses*6>=samples;
        good=poor?0:good+samples;
        if(good>=240)retries=0;
        bad=poor?bad+1:0;
        samples=misses=0;
        if(bad<2 && weak<3)return false;
        // Let AppKit schedule native intervals. No waiting, no manual
        // drops, and no additional resolution cut on a presentation stall.
        b.paced=true;
        b.pressure=b.clear=0;
        ahead66=false;clean66=0;
        hold=120u<<retries;
        if(retries<2)++retries;
        bad=weak=period=unshown=0;
        return true;
    }
};
