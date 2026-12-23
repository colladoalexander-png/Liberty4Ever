package com.libertyrecomp;
import java.util.LinkedHashMap;
import java.util.Map;
/** Hash-pinned optional driver packages. See native/DRIVERS.md. */
final class BundledDrivers {
    static final class Bundle {
        final String mode, asset, label, library, zipHash;
        final int minApi;
        final Map<String,String> files;
        Bundle(String mode,String asset,String label,int minApi,String library,String zipHash,Map<String,String> files) {
            this.mode=mode;this.asset="drivers/"+asset;this.label=label;this.minApi=minApi;
            this.library=library;this.zipHash=zipHash;this.files=java.util.Collections.unmodifiableMap(files);
        }
    }
    static final Map<String,Bundle> ALL;
    static {
        Map<String,Bundle> bundles=new LinkedHashMap<>();
        {
            Map<String,String> files=new LinkedHashMap<>();
            files.put("meta.json","34612559beda861abcdf5e7f5837be84d6efc9c8abfebc03b005fd0d6abc38e7");
            files.put("libvulkan_freedreno.so","dd27691d6963991addce9f74be93b8a3b4c266cc8527111d11a306372879b6b6");
            bundles.put("turnip_r4",new Bundle("turnip_r4","Turnip_v27.0.0-R4.zip","Turnip 27.0.0-R4 (bundled)",29,"libvulkan_freedreno.so","d4405b137f5938ee5de11f70a718bd81786d1607420e205d62ad35d63ea4aed6",files));
        }
        {
            Map<String,String> files=new LinkedHashMap<>();
            files.put("meta.json","b6dae160802aec1ab48a0953fd9b09d76465a282c4a1d134645218af2a62d9d3");
            files.put("libvulkan_freedreno.so","4fd2fd30311af301ae5564139bc24cc727390d4dc3c90a20192c25ec91287c59");
            bundles.put("turnip",new Bundle("turnip","turnip-r6.zip","Turnip 26.3.0-R6 (previous)",29,"libvulkan_freedreno.so","5fa2305eb9eff64d9347a670e6ca5ef7c518f60e9e782a4db7ee5588c9852d81",files));
        }
        {
            Map<String,String> files=new LinkedHashMap<>();
            files.put("SHA256SUMS.txt","b9557c037f2b2e08a36918daea9208d0e7dd0351ddb28160a1232362e54d32bb");
            files.put("libvulkan_panfrost.so","62c2b3f98ca987d5ab50b6f01e2d2c1c5b3ee995fe93666aa5da9415f65c3348");
            files.put("meta.json","faa65ebe6115ec6696279a521a02254d3af1a87b734c9273a2cd3d5c1cd4a123");
            bundles.put("panvk",new Bundle("panvk","Mesa-PanVK-Android-v26.3.1-795ca7ff-adrenotools.zip","PanVK Kbase 26.3.1 (experimental)",29,"libvulkan_panfrost.so","7e2e9987bbebefb06f52b2570e61e6208503d4d3a10a395b97aea9b6e1fad9e4",files));
        }
        {
            Map<String,String> files=new LinkedHashMap<>();
            files.put("meta.json","3ab4c4f75405faf1376901c0fa227ebc1620928bd54835375726e7848b8b6751");
            files.put("vulkan.radeon.so","2032574659edba04e759acef8c6cd7e94e8040eb0314b1d48756a93360274bfe");
            files.put("NOTICE.txt","b29b68c54946d4eb2ab86c8066b375fee423915b09191b945a68820141757c08");
            bundles.put("radv195",new Bundle("radv195","radv-xclipse-27.0.0-devel-1fb017b.zip","RADV Xclipse 1.9.5 (experimental)",34,"vulkan.radeon.so","fb3e499f9f15ace690423a983f07cb40d7288384895f64a286ba75aed141f216",files));
        }
        {
            Map<String,String> files=new LinkedHashMap<>();
            files.put("meta.json","e4bef43957b5754a1e0d1a0032134db0465508e4bc75e423f4b175bcc34eddc1");
            files.put("libvulkan_freedreno.so","919a19b3d49880292d88dd35ff92b516ca7c929a3321d62452e1361c3ceeefc5");
            bundles.put("turnip_v43",new Bundle("turnip_v43","Turnip-710-720-722-v4.3.zip","Turnip Mesa 27.0.0-devel · Vauzi v4.3",29,"libvulkan_freedreno.so","45ac070f30086cb67bd6f24600199293192c3fa4810c402b25ac185967a3b5e6",files));
        }
        {
            Map<String,String> files=new LinkedHashMap<>();
            files.put("meta.json","0a4b8545e9e05a076963441dae006b1ad455b482047b92dd86eb8c5b14c2c437");
            files.put("vulkan.radeon.so","286aacb0dece09fc8e33c616b8a8a7e4ef5c827feb1d1bfc2bf12cc8b9e19f56");
            files.put("NOTICE.txt","b29b68c54946d4eb2ab86c8066b375fee423915b09191b945a68820141757c08");
            bundles.put("radv18",new Bundle("radv18","radv-xclipse-1.8.zip","RADV Xclipse 1.8 (previous)",34,"vulkan.radeon.so","0545b1b24817cc0ed4a9e4fc440a7080cbaf69a9ce5d1e4bb22b0e697129c223",files));
        }
        ALL=java.util.Collections.unmodifiableMap(bundles);
    }
    private BundledDrivers() {}
}
