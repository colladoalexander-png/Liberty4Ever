package com.libertyrecomp;

import android.content.Context;
import android.content.res.AssetManager;
import android.util.Log;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;

/**
 * Copies the bundled list of known graphics effects ("seed" pipeline recipes)
 * next to the engine's own learned recipes, so a new install prepares them at
 * startup instead of compiling each effect the first time it appears in game.
 */
final class PipelineSeed {
    private static final String TAG = "PipelineSeed";
    static final String ASSET = "pipeline-seed.recipes";
    /** Same folder the engine uses: LibertyRecomp/shader_cache/gta4-native/<title id>. */
    private static final String TITLE_FOLDER = "LibertyRecomp/shader_cache/gta4-native/545407f2";

    static void install(Context context, File dataRoot) {
        if (dataRoot == null) return;
        File folder = new File(dataRoot, TITLE_FOLDER);
        File target = new File(folder, "seed.recipes");
        AssetManager assets = context.getAssets();
        try (InputStream probe = assets.open(ASSET)) {
            byte[] bundled = readAll(probe);
            if (target.isFile() && target.length() == bundled.length && sameContent(target, bundled)) return;
            if (!folder.isDirectory() && !folder.mkdirs()) throw new IOException("Cannot create " + folder);
            File temporary = new File(folder, "seed.recipes.tmp");
            try (OutputStream out = new FileOutputStream(temporary)) { out.write(bundled); }
            if (!temporary.renameTo(target)) throw new IOException("Cannot replace " + target);
            Log.i(TAG, "graphics seed installed: " + bundled.length + " bytes");
        } catch (java.io.FileNotFoundException missing) {
            // Builds without a bundled seed keep learning effects on demand.
        } catch (IOException error) {
            Log.w(TAG, "graphics seed not installed", error);
        }
    }

    private static boolean sameContent(File file, byte[] bundled) throws IOException {
        try (InputStream in = new FileInputStream(file)) {
            byte[] current = readAll(in);
            return java.util.Arrays.equals(current, bundled);
        }
    }

    private static byte[] readAll(InputStream in) throws IOException {
        java.io.ByteArrayOutputStream out = new java.io.ByteArrayOutputStream(1 << 20);
        byte[] buffer = new byte[1 << 16];
        for (int n; (n = in.read(buffer)) > 0;) out.write(buffer, 0, n);
        return out.toByteArray();
    }

    private PipelineSeed() {}
}
