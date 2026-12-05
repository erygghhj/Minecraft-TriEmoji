package org.libsdl.app;

import android.app.Activity;
import android.content.Intent;
import android.database.Cursor;
import android.net.Uri;
import android.provider.OpenableColumns;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.util.ArrayList;

public class ImagePicker {
    public static final int REQ_CODE = 4242;
    private static ArrayList<String> pending = new ArrayList<String>();
    public static native void onFiles(String[] paths);

    public static void pick() {
        Activity a = SDLActivity.getCurrentActivity();
        if (a == null) return;
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType("image/*");
        i.putExtra(Intent.EXTRA_ALLOW_MULTIPLE, true);
        a.startActivityForResult(i, REQ_CODE);
    }

    public static boolean handle(Activity a, int requestCode, int resultCode, Intent data) {
        if (requestCode != REQ_CODE) return false;
        if (resultCode != Activity.RESULT_OK || data == null) return true;
        pending.clear();
        if (data.getClipData() != null) {
            int n = data.getClipData().getItemCount();
            for (int k = 0; k < n; k++) {
                Uri u = data.getClipData().getItemAt(k).getUri();
                String p = copyToCache(a, u);
                if (p != null) pending.add(p);
            }
        } else if (data.getData() != null) {
            String p = copyToCache(a, data.getData());
            if (p != null) pending.add(p);
        }
        if (!pending.isEmpty()) {
            onFiles(pending.toArray(new String[0]));
        }
        return true;
    }

    private static String copyToCache(Activity a, Uri uri) {
        try {
            String name = "img_" + System.currentTimeMillis() + ".png";
            Cursor c = a.getContentResolver().query(uri, null, null, null, null);
            if (c != null) {
                int idx = c.getColumnIndex(OpenableColumns.DISPLAY_NAME);
                if (idx >= 0 && c.moveToFirst()) {
                    String dn = c.getString(idx);
                    if (dn != null && dn.length() > 0) name = "img_" + System.currentTimeMillis() + "_" + dn;
                }
                c.close();
            }
            File out = new File(a.getCacheDir(), name);
            InputStream in = a.getContentResolver().openInputStream(uri);
            FileOutputStream fo = new FileOutputStream(out);
            byte[] buf = new byte[8192];
            int r;
            while ((r = in.read(buf)) > 0) fo.write(buf, 0, r);
            fo.close();
            in.close();
            return out.getAbsolutePath();
        } catch (Exception e) {
            return null;
        }
    }
}
