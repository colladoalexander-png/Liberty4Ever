package com.libertyrecomp;
import java.util.Locale;
import java.util.regex.Pattern;
/** Admission checks only. Actual Vulkan capabilities are verified at startup. */
final class DriverPolicy {
    private static final Pattern TURNIP=Pattern.compile(".*adreno\\D*[67]\\d{2}\\b.*");
    private static final Pattern TURNIP_NEW=Pattern.compile(".*adreno\\D*[678]\\d{2}\\b.*");
    /** PanVK-kbase 26.3.1: Bifrost (v6/v7), Valhall JM (v9) and CSF v10-v14. Mali-G2 (v15) is not supported. */
    private static final Pattern PANVK=Pattern.compile(".*(?:mali|immortalis)[- ]*(?:g(?:31|51|52|71|72|76|57|68|77|78|310|510|610|710|615|715|620|720|625|725|925)|g1)\\b.*");
    private static final Pattern RADV_NEW=Pattern.compile(".*xclipse\\D*(?:530|540|550|920|940|950|960)\\b.*");
    static boolean supports(String mode,String renderer,int api) {
        String gpu=renderer==null ? "" : renderer.toLowerCase(Locale.ROOT);
        switch(mode) {
            case "turnip_r4":
            case "turnip_v43":
                return api>=29 && TURNIP_NEW.matcher(gpu).matches();
            case "turnip": return api>=29 && TURNIP.matcher(gpu).matches();
            case "panvk": return api>=29 && PANVK.matcher(gpu).matches();
            case "radv195":
            case "radv18": return api>=34 && RADV_NEW.matcher(gpu).matches();
            default: return "system".equals(mode)||"auto".equals(mode);
        }
    }
    static String reason(String mode,String renderer,int api){
        int minimum=mode.startsWith("radv")?34:29;
        if(api<minimum)return "Requires Android "+(minimum==34?"14":"10")+" or later";
        if(renderer==null||renderer.trim().isEmpty())return "GPU not identified; use System or import a matching driver";
        if(!supports(mode,renderer,api))return mode.equals("panvk")?"This bundled PanVK package does not admit this GPU":mode.startsWith("radv")?"This bundled RADV package does not admit this Xclipse model":"Requires a matching Adreno GPU";
        switch(mode){
            case "turnip_r4": return "Mesa upstream (Vulkan 1.4.370), one driver for Adreno 6xx/7xx/8xx";
            case "turnip": return "Previous bundled Turnip; use it if 27.0.0-R4 misbehaves";
            case "turnip_v43": return "Candidate for Adreno 6xx/7xx/8xx; includes 613, 710, 720 and 722 changes";
            case "panvk": return "Universal Mali build (Bifrost, Valhall, 5th gen); experimental";
            case "radv195": return "Newest Xclipse build; keep 1.8 if a game behaves worse";
            default: return "GPU/API admitted; Vulkan features and gameplay still need device checks";
        }
    }
    /** Automatic uses the newest bundled Turnip on admitted Adreno GPUs and the system driver elsewhere. */
    static String automatic(String gpu,int api) { return supports("turnip_r4",gpu,api) ? "turnip_r4" : "system"; }
    private DriverPolicy() {}
}
