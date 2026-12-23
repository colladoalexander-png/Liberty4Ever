package com.libertyrecomp;
public class DriverPolicyTest {
 public static void main(String[] args) {
  // Automatic: Turnip 27.0.0-R4 on every admitted Adreno 6xx/7xx/8xx, System elsewhere.
  assert DriverPolicy.automatic("Adreno (TM) 650",29).equals("turnip_r4");
  assert DriverPolicy.automatic("Adreno (TM) 750",35).equals("turnip_r4");
  assert DriverPolicy.automatic("Adreno 830",35).equals("turnip_r4");
  assert DriverPolicy.automatic("Adreno (TM) 750",28).equals("system");
  assert DriverPolicy.automatic("Mali-G715",35).equals("system");
  assert DriverPolicy.automatic("Samsung Xclipse 940",35).equals("system");
  for(int model:new int[]{610,613,618,630,650,660,680,690,710,720,722,725,730,735,740,750,810,825,829,830,840})
   assert DriverPolicy.supports("turnip_r4","Adreno (TM) "+model,29):model;
  assert !DriverPolicy.supports("turnip_r4","Adreno 540",35);
  assert !DriverPolicy.supports("turnip_r4","Adreno 7100",35);
  assert !DriverPolicy.supports("turnip_r4","Mali-G720",35);
  // Previous Turnip R6: Adreno 6xx/7xx only.
  assert DriverPolicy.supports("turnip","Adreno (TM) 750",29);
  assert !DriverPolicy.supports("turnip","Adreno 830",35);
  assert !DriverPolicy.supports("turnip",null,35);
  assert !DriverPolicy.supports("turnip","Adreno 7500",35);
  // PanVK 26.3.1: universal Mali build from Android 10; Mali-G2 is not admitted.
  for(String gpu:new String[]{"Mali-G52","Mali-G57 MC2","Mali-G68","Mali-G76","Mali-G610 MC4","Mali-G615 MC2","Mali-G710","Mali-G715","Immortalis-G720","Mali-G625","Mali-G725","Immortalis-G925","Mali-G1-Ultra"})
   assert DriverPolicy.supports("panvk",gpu,29):gpu;
  assert !DriverPolicy.supports("panvk","Mali-G2-Ultra",35);
  assert !DriverPolicy.supports("panvk","Mali-G57",28);
  assert !DriverPolicy.supports("panvk","Adreno 750",35);
  // RADV Xclipse 1.9.5 and 1.8: Xclipse 530 to 960, Android 14+.
  for(String mode:new String[]{"radv195","radv18"}){
   assert DriverPolicy.supports(mode,"Samsung Xclipse 940",34);
   assert DriverPolicy.supports(mode,"Samsung Xclipse 960",34);
   assert !DriverPolicy.supports(mode,"Samsung Xclipse 940",33);
   assert !DriverPolicy.supports(mode,"Samsung Xclipse 970",35);
  }
  // Removed bundles are not admitted any more.
  assert !DriverPolicy.supports("radv","Samsung Xclipse 940",34);
  assert !DriverPolicy.supports("esmeringhoy","Adreno 750",35);
  assert !DriverPolicy.supports("turnip_v38","Adreno 710",29);
  for(int model:new int[]{613,618,630,650,660,680,690,710,720,722,725,730,735,740,750,810,825,829,830,840})
   assert DriverPolicy.supports("turnip_v43","Adreno (TM) "+model,35):model;
  assert !DriverPolicy.supports("turnip_v43","Mali-G720",35);
  assert !DriverPolicy.supports("turnip_v43","Adreno 7100",35);
  assert !DriverPolicy.supports("turnip_v43","Adreno 710",28);
  assert DriverPolicy.reason("panvk","Mali-G715",28).contains("Android 10");
  assert DriverPolicy.reason("radv195","Xclipse 940",33).contains("Android 14");
  assert DriverPolicy.reason("radv195","Xclipse 970",35).contains("does not admit");
  assert DriverPolicy.reason("panvk","Mali-G2-Ultra",35).contains("does not admit");
  System.out.println("Driver admission regression checks passed");
 }
}
