    // Take in a little cloth as the helm bites. Use the actual blade and
    // yaw from the last step, so countersteering does not snap sails open.
    // Keep the original fleet order for ships sailing the longer arc.
    if(trimming46() && !spin && !inspect && !showLines && sailOrder>0.f){
       float wheel=.46f*fabsf(blade)+1.84f*fabsf(turnRate);
       float effort=SailPlan::ease((wheel-.055f)/.40f);
       float loaded=SailPlan::ease(velocity/5.f)*SailPlan::ease(windRatio/.53f);
       sailOrder-=(sailOrder-.81f*min(sailOrder,1.f))*effort*loaded;
    }
