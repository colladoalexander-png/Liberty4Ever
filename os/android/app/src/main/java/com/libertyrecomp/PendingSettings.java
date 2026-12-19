package com.libertyrecomp;
import android.app.*;
import java.io.*;
import java.util.*;
/** Restart-only edits live separately so a running engine cannot overwrite them. */
final class PendingSettings {
 static File file(File data){return NextLaunchConfig.file(data);}
 static Map<String,String> read(File data)throws IOException{return NextLaunchConfig.read(data);}
 static boolean pending(File data){try{return !read(data).isEmpty();}catch(IOException e){return true;}}
 static void save(File data,Map<String,String> values)throws IOException{NextLaunchConfig.save(data,values);}
 static void activate(File data)throws IOException{NextLaunchConfig.activate(data);}

 static void prompt(Activity a,File data,boolean playing){
  if(playing&&a instanceof LibertyActivity){
   ModernUi.builder(a).setTitle("Restart to apply").setMessage("These changes need the game to restart. Restart now to apply them, or keep playing and they'll apply next time you start the game.\n\nProgress since your last save is lost when restarting.")
    .setPositiveButton("Restart",(d,w)->((LibertyActivity)a).restartForSettings()).setNegativeButton("Later",null).show();
   return;
  }
  ModernUi.builder(a).setTitle("Settings saved").setMessage("These changes will apply when you press Play.").setPositiveButton("OK",null).show();
 }
 private PendingSettings(){}
}
