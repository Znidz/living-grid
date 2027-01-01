package com.znidz.livinggrid;

import android.app.Activity;
import android.app.PendingIntent;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.content.pm.ApplicationInfo;
import android.content.pm.PackageInfo;
import android.content.pm.PackageInstaller;
import android.content.pm.PackageManager;
import android.content.pm.Signature;
import android.os.Build;
import android.util.Log;
import java.io.BufferedReader;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.FileReader;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.util.Arrays;
import java.util.HashSet;

/** UPDATE in the menu. Nothing is asked of the internet until the person presses it: once to look for a newer release on GitHub, once more to fetch it. Android then asks them itself before it installs. */
final class Update {
    private static final String DONE = "com.znidz.livinggrid.UPDATED";
    private static volatile String says = "CHECK NOW", next;      // what the menu shows; the newer version, once one is found
    private static volatile boolean busy; private static boolean listening;

    static String says() { return says; }
    private static void say(String s) { if (!s.equals(says)) Log.i("LivingGrid", "update: " + s); says = s; }

    static void press(final Activity a) {
        if (busy) return; busy = true; final String v = next; say(v == null ? "CHECKING" : "LOADING");
        new Thread() { @Override public void run() { try { if (v == null) look(a); else fetch(a, v); } catch (Exception e) { Log.w("LivingGrid", "update", e); say("NO CONNECTION"); } busy = false; } }.start();
    }
    private static String base(Context c) {                       // a debug build can be told to look elsewhere, for android/try.sh
        if ((c.getApplicationInfo().flags & ApplicationInfo.FLAG_DEBUGGABLE) != 0) try (BufferedReader r = new BufferedReader(new FileReader(new File(c.getFilesDir(), "update-from")))) { return r.readLine().trim(); } catch (Exception e) { }
        return "https://github.com/Znidz/living-grid/releases";
    }
    private static HttpURLConnection open(String u) throws Exception { HttpURLConnection h = (HttpURLConnection) new URL(u).openConnection(); h.setConnectTimeout(15000); h.setReadTimeout(30000); h.setRequestProperty("User-Agent", "LivingGrid"); return h; }
    static int compare(String a, String b) {                      // 0.10 is newer than 0.9
        String[] x = a.split("\\."), y = b.split("\\."); for (int i = 0; i < Math.max(x.length, y.length); i++) { int p = i < x.length ? Integer.parseInt(x[i]) : 0, q = i < y.length ? Integer.parseInt(y[i]) : 0; if (p != q) return p < q ? -1 : 1; } return 0;
    }
    private static void look(Activity a) throws Exception {
        HttpURLConnection h = open(base(a) + "/latest"); h.setInstanceFollowRedirects(false); String to = h.getHeaderField("Location"); h.disconnect();      // it leads to .../tag/v0.8
        String v = to == null ? "" : to.substring(to.lastIndexOf('/') + 1); if (!v.matches("v\\d+(\\.\\d+)*")) { say("NO CONNECTION"); return; } v = v.substring(1);
        if (compare(v, a.getPackageManager().getPackageInfo(a.getPackageName(), 0).versionName) > 0) { next = v; say("GET " + v); } else say("UP TO DATE");
    }
    private static void fetch(Activity a, String v) throws Exception {
        File f = new File(a.getCacheDir(), "update.apk"); HttpURLConnection h = open(base(a) + "/download/v" + v + "/Living-Grid-Android.apk"); if (h.getResponseCode() != 200) { say("NO CONNECTION"); return; }
        long all = h.getContentLength(), got = 0; byte[] b = new byte[65536]; try (InputStream i = h.getInputStream(); OutputStream o = new FileOutputStream(f)) { for (int n; (n = i.read(b)) > 0; ) { o.write(b, 0, n); got += n; if (all > 0) say("LOADING " + got * 100 / all + "%"); } }
        if (all > 0 && got != all) { say("NO CONNECTION"); return; }
        PackageManager p = a.getPackageManager(); PackageInfo it = p.getPackageArchiveInfo(f.getPath(), flag()), me = p.getPackageInfo(a.getPackageName(), flag());
        if (it == null || !a.getPackageName().equals(it.packageName)) { say("BAD FILE"); return; }
        if (!same(it, me)) { say("UNINSTALL FIRST"); return; }      // signed with another key: Android would refuse it
        install(a, f);
    }
    @SuppressWarnings("deprecation") private static int flag() { return Build.VERSION.SDK_INT >= 28 ? PackageManager.GET_SIGNING_CERTIFICATES : PackageManager.GET_SIGNATURES; }
    @SuppressWarnings("deprecation") private static Signature[] keys(PackageInfo p) { return Build.VERSION.SDK_INT >= 28 ? p.signingInfo == null ? null : p.signingInfo.getApkContentsSigners() : p.signatures; }
    private static boolean same(PackageInfo a, PackageInfo b) { Signature[] x = keys(a), y = keys(b); return x == null || y == null || new HashSet<>(Arrays.asList(x)).equals(new HashSet<>(Arrays.asList(y))); }

    private static void install(Activity a, File f) throws Exception {
        final Context c = a.getApplicationContext(); listen(c); PackageInstaller in = c.getPackageManager().getPackageInstaller(); PackageInstaller.SessionParams sp = new PackageInstaller.SessionParams(PackageInstaller.SessionParams.MODE_FULL_INSTALL); sp.setAppPackageName(c.getPackageName());
        int id = in.createSession(sp); try (PackageInstaller.Session s = in.openSession(id)) {
            try (InputStream i = new FileInputStream(f); OutputStream o = s.openWrite("app", 0, f.length())) { byte[] b = new byte[65536]; for (int n; (n = i.read(b)) > 0; ) o.write(b, 0, n); s.fsync(o); }
            say("INSTALLING"); s.commit(PendingIntent.getBroadcast(c, id, new Intent(DONE).setPackage(c.getPackageName()), PendingIntent.FLAG_UPDATE_CURRENT | (Build.VERSION.SDK_INT >= 31 ? PendingIntent.FLAG_MUTABLE : 0)).getIntentSender()); }
        f.delete();
    }
    private static synchronized void listen(Context c) {
        if (listening) return; listening = true; BroadcastReceiver r = new BroadcastReceiver() { @SuppressWarnings("deprecation") @Override public void onReceive(Context c, Intent i) {
            int st = i.getIntExtra(PackageInstaller.EXTRA_STATUS, PackageInstaller.STATUS_FAILURE); Log.i("LivingGrid", "update: status " + st + " " + i.getStringExtra(PackageInstaller.EXTRA_STATUS_MESSAGE));
            if (st == PackageInstaller.STATUS_PENDING_USER_ACTION) { Intent ask = i.getParcelableExtra(Intent.EXTRA_INTENT); try { c.startActivity(ask.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)); } catch (Exception e) { say("NOT ALLOWED"); } }
            else if (st == PackageInstaller.STATUS_FAILURE_ABORTED) say("GET " + next); else if (st != PackageInstaller.STATUS_SUCCESS) say(st == PackageInstaller.STATUS_FAILURE_CONFLICT ? "UNINSTALL FIRST" : "NOT INSTALLED"); } };
        if (Build.VERSION.SDK_INT >= 33) c.registerReceiver(r, new IntentFilter(DONE), Context.RECEIVER_NOT_EXPORTED); else c.registerReceiver(r, new IntentFilter(DONE));
    }
}
