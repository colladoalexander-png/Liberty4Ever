package com.libertyrecomp;
final class RefreshPolicy {
    static float choose(float[] rates,float cap) {return choose(rates,cap,false);}
    static float choose(float[] rates,float cap,boolean battery) {
        float maximum=0,best=0;
        for(float hz:rates) {
            if(!Float.isFinite(hz)||hz<24||hz>360)continue;
            maximum=Math.max(maximum,hz);
            if(cap>0&&hz+0.5f>=cap) {
                float multiple=hz/cap;
                if(Math.abs(multiple-Math.round(multiple))<0.025f)best=battery?(best==0?hz:Math.min(best,hz)):Math.max(best,hz);
            }
        }
        if(battery&&cap>0&&cap<=30.5f&&best>0&&best+0.5f<2*cap) {
            // A screen at exactly the cap (30 Hz for 30 FPS) turns every slightly late
            // frame into a full extra refresh (15 FPS). Keep the lowest multiple of at
            // least twice the cap when the phone has one.
            float doubled=surfaceRate(rates,cap,0);
            if(doubled>=2*cap-0.5f)best=doubled;
        }
        return best>0?best:maximum;
    }
    /**
     * Frame rate to declare on the game surface. Declaring the cap itself (30) lets
     * LTPO/VRR panels drop to 30 Hz, and then any frame that misses 33 ms waits a
     * whole extra refresh (66 ms, 15 FPS). Declaring the smallest supported whole
     * multiple of at least twice the cap (60 for a 30 FPS cap) keeps the cap but
     * shows a late frame on the next 16.7 ms refresh instead.
     */
    static float surfaceRate(float[] rates,float cap,float fallback) {
        if(!(cap>0)||!Float.isFinite(cap))return fallback;
        float best=0;
        for(float hz:rates) {
            if(!Float.isFinite(hz)||hz<24||hz>360||hz+0.5f<2*cap)continue;
            float multiple=hz/cap;
            if(Math.abs(multiple-Math.round(multiple))<0.025f)best=best==0?hz:Math.min(best,hz);
        }
        return best>0?best:cap;
    }
}
