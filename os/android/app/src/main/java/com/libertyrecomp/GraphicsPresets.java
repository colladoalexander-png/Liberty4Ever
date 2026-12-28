package com.libertyrecomp;

import android.app.ActivityManager;
import android.content.Context;
import java.util.LinkedHashMap;
import java.util.Locale;
import java.util.Map;

/**
 * One-tap graphics presets. Each preset only fills settings that already exist,
 * so the player can still change any single value afterwards.
 */
final class GraphicsPresets {
    static final int LOW=0,MEDIUM=1,HIGH=2,ULTRA=3;
    static final String[] NAMES={"Low","Medium","High","Ultra"};
    private static final String[] HINTS={
        "Entry-level phones (4 GB RAM, Adreno 610, Mali-G57)",
        "Mid-range phones",
        "Recent high-end phones",
        "Maximum detail, short sessions"
    };

    static String label(int tier,int recommended){
        return NAMES[tier]+" · "+HINTS[tier]+(tier==recommended?" · Recommended":"");
    }

    /** Values for every setting the preset controls, in display order. */
    static Map<String,String> values(int tier){
        Map<String,String> v=new LinkedHashMap<>();
        v.put("resolution",tier>=HIGH?"1080p":"720p");
        v.put("gta4_native_upscaler","fsr1");
        v.put("gta4_fsr1_quality",new String[]{"performance","quality","quality","ultra_quality"}[tier]);
        v.put("gta4_native_anti_aliasing",tier==LOW?"off":tier==ULTRA?"smaa":"fxaa");
        if(tier==ULTRA)v.put("gta4_native_smaa_quality","high");
        if(tier<=MEDIUM)v.put("gta4_frame_limit","30");
        v.put("gta4_dynamic_draw_distance","true");
        v.put("gta4_draw_distance_scale",new String[]{"0.6","0.75","0.9","1.1"}[tier]);
        // Sun shadows redraw every N frames: ~1/N of the per-frame cost (about 5 ms
        // per frame on an Adreno 750 when drawn every frame).
        // Sun shadows are either off or redrawn every frame: GTA IV's shadow map follows the
        // camera, so a map kept for 2-3 frames no longer lines up and shadows flicker.
        v.put("gta4_native_shadow_interval",new String[]{"0","0","1","1"}[tier]);
        v.put("gta4_shadow_cascade_count",new String[]{"2","3","0","0"}[tier]);
        // Measured on an Adreno 750: 512 base size, 1.5 distance and all cascades cost
        // ~7.9 ms of GPU time per frame versus ~0.3 ms at 256 / 1.0. Keep High at
        // 256 / 1.0 and leave the heavier combination to Ultra only.
        v.put("gta4_shadow_map_base_size",new String[]{"256","256","256","512"}[tier]);
        v.put("gta4_shadow_distance_scale",new String[]{"1.0","1.0","1.0","1.5"}[tier]);
        v.put("gta4_reflection_resolution",new String[]{"quarter","half","original","1080p"}[tier]);
        v.put("gta4_water_reflection_resolution","inherit");
        v.put("gta4_mirror_reflection_resolution","inherit");
        v.put("gta4_reflection_aa",tier==ULTRA?"2x":"off");
        v.put("gta4_reflection_capture_distance",new String[]{"near","near","original","extended"}[tier]);
        v.put("gta4_native_water_reflection_interval",new String[]{"0","0","2","1"}[tier]);
        v.put("gta4_native_environment_reflection_interval",new String[]{"0","0","2","1"}[tier]);
        v.put("gta4_motion_blur","false");
        String density=new String[]{"0.6","0.85","1.0","1.25"}[tier];
        v.put("gta4_traffic_density_scale",density);
        v.put("gta4_ped_density_scale",density);
        v.put("gta4_scenario_ped_density_scale",density);
        v.put("gta4_parked_car_density_scale",density);
        v.put("gta4_streaming_budget_scale",new String[]{"1.0","1.25","1.5","2.0"}[tier]);
        v.put("gta4_model_lod_distance_scale",new String[]{"0.6","0.8","1.0","1.25"}[tier]);
        v.put("gta4_native_texture_memory_limit_mb",new String[]{"384","768","0","0"}[tier]);
        // Every preset turns Thermal Guard on for now: on a Galaxy S24 Ultra, High at
        // 30 FPS reached 64 °C and a third of the GPU clock within two minutes without it.
        // Revisit once heat improves; the player can still turn it off by hand.
        v.put("android_thermal_guard","true");
        return v;
    }

    /**
     * Suggests a preset from installed RAM and, when known, the GPU name.
     * Never suggests Ultra: that is always the player's own choice.
     */
    static int recommended(Context context,String gpu){
        long ramGb=0;
        try{
            ActivityManager am=(ActivityManager)context.getSystemService(Context.ACTIVITY_SERVICE);
            ActivityManager.MemoryInfo info=new ActivityManager.MemoryInfo();
            if(am!=null){am.getMemoryInfo(info);ramGb=(info.totalMem+(512L<<20))>>30;}
        }catch(RuntimeException ignored){}
        if(ramGb>0&&ramGb<=4)return LOW;
        int gpuTier=gpuTier(gpu);
        if(gpuTier>=0)return ramGb>0&&ramGb<=6?Math.min(gpuTier,MEDIUM):gpuTier;
        return ramGb>=8?MEDIUM:LOW;
    }

    /** -1 when the GPU name is unknown. */
    static int gpuTier(String gpu){
        if(gpu==null||gpu.isEmpty())return -1;
        String g=gpu.toLowerCase(Locale.ROOT);
        int adreno=number(g,"adreno");
        if(adreno>0){
            if(adreno>=730)return HIGH;
            if(adreno>=640)return MEDIUM;
            return LOW;
        }
        int xclipse=number(g,"xclipse");
        if(xclipse>0)return xclipse>=940?HIGH:MEDIUM;
        if(g.contains("immortalis"))return HIGH;
        int mali=number(g,"mali-g");
        if(mali>0){
            if(mali>=710)return HIGH;
            if(mali>=610&&mali<700)return MEDIUM;
            if(mali>=77&&mali<100)return MEDIUM;
            return LOW;
        }
        return -1;
    }

    private static int number(String text,String prefix){
        int at=text.indexOf(prefix);if(at<0)return -1;
        int i=at+prefix.length();while(i<text.length()&&!Character.isDigit(text.charAt(i)))i++;
        int start=i;while(i<text.length()&&Character.isDigit(text.charAt(i)))i++;
        if(start==i)return -1;
        try{return Integer.parseInt(text.substring(start,i));}catch(NumberFormatException e){return -1;}
    }

    private GraphicsPresets(){}
}
