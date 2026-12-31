package com.example.xhh;
import android.content.*;
import android.app.AlertDialog;
import android.database.Cursor;
import android.net.Uri;
import android.os.*;
import android.provider.DocumentsContract;
import android.provider.MediaStore;
import android.provider.OpenableColumns;
import android.provider.Settings;
import java.io.*;
import java.util.*;
/** 文件进出：资源包怎么找到、存档备份放哪、日志怎么发。文件认不认得都由本地那头说（main/app/carry.h），这里只管拿到和送走。规矩见 交接/玩家找文件.md */
final class Hold {
    static final int FILE = 0, AGAIN = 1, DROP = 2, FORGET = 3, SEARCH = 4, BOOK = 5, PHOTO = 6;      // 和 bring.inc 的 BRING_ 同一套数
    static final int GONE = -1, SHUT = -2, NONE = -3, NOLEAVE = -4;      // 没有文件号时说为什么：没选；打不开；找过了，没有（本地那头用）；没给权限
    static final String FROM = "from", BOOKS = "小航海时代/存档备份";      // FROM：选来的是哪个文件，记着：抄到一半退出去了，下回自己接着
    final Sea m;
    Hold(Sea m) {this.m = m;}
    SharedPreferences notes() {return m.getPreferences(Context.MODE_PRIVATE);}
    static void go(Runnable r) {new Thread(r, "文件").start();}
    static void log(String s) {android.util.Log.w("hailu", s);}
    static void back(int what, int fd, long size, boolean drop, String name) {Sea.tell(() -> Sea.brought(what, fd, size, drop, name));}
    // ---------- 从别的应用进来：在文件管理、下载列表、网盘里点它，或者分享给我们 ----------
    void intent(Intent i) {
        final String a = i == null ? null : i.getAction();final Uri u = Intent.ACTION_VIEW.equals(a) ? i.getData() : Intent.ACTION_SEND.equals(a) ? i.getParcelableExtra(Intent.EXTRA_STREAM, Uri.class) : null;
        if (u != null) take(FILE, u, true, i.getFlags());
    }
    void choose(int what) {
        final Uri down = DocumentsContract.buildDocumentUri("com.android.externalstorage.documents", "primary:Download" + (what == BOOK ? "/" + BOOKS : ""));
        try {
            if (what == FILE || what == BOOK) {m.startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("*/*").putExtra(DocumentsContract.EXTRA_INITIAL_URI, down), what);return;}
            if (what == PHOTO) {      // 系统自己的挑图页，不要权限；有的机器没有，就用选文件那一页
                try {m.startActivityForResult(new Intent(MediaStore.ACTION_PICK_IMAGES).setType("image/*"), what);} catch (ActivityNotFoundException e) {m.startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("image/*"), what);}return;
            }
            if (what == SEARCH) {
                if (Environment.isExternalStorageManager()) {Sea.tell(() -> Sea.hunt(Environment.getExternalStorageDirectory().getPath(), true));return;}
                m.startActivityForResult(new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION, Uri.parse("package:" + m.getPackageName())), what);return;      // 只有玩家点了“帮我找”才走到这里
            }
        } catch (Exception e) {log("打不开系统的页面 " + e);back(what, what == SEARCH ? NOLEAVE : SHUT, 0, false, "");return;}      // 有的手机没有给全部文件权限的那一页
        final String s = notes().getString(FROM, null);
        if (what == AGAIN) {if (s != null) take(FILE, Uri.parse(s), false, 0);else own();return;}      // 应用自己的夹子不要权限，先看一眼：用数据线拷进来的就在那儿
        if (s != null) go(() -> {
            final Uri u = Uri.parse(s);
            if (what == DROP) try {if ("file".equals(u.getScheme()) ? !new File(u.getPath()).delete() : !DocumentsContract.deleteDocument(m.getContentResolver(), u)) log("没删掉原来那个文件");} catch (Exception e) {log("没删掉原来那个文件 " + e);}
            try {m.getContentResolver().releasePersistableUriPermission(u, Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_GRANT_WRITE_URI_PERMISSION);} catch (Exception e) {}
            notes().edit().remove(FROM).apply();
        });
    }
    void own() {final File d = m.getExternalFilesDir(null);if (d != null) Sea.tell(() -> Sea.hunt(d.getPath(), false));}
    void result(int q, Intent d) {
        if (q == SEARCH) {if (Environment.isExternalStorageManager()) choose(SEARCH);else back(q, NOLEAVE, 0, false, "");return;}
        final Uri u = d == null ? null : d.getData();if (u == null) {back(q, GONE, 0, false, "");return;}
        take(q, u, true, d.getFlags());
    }
    /** 打开这份，交给本地那头。在网盘里的可能要等它下载，不占着界面。fresh：刚选的，打不开要说一声；上回的打不开就当没有 */
    void take(int what, Uri u, boolean fresh, int flags) {
        go(() -> {
            final ContentResolver r = m.getContentResolver();int fd = -1;long size = 0;boolean drop = false;String name = u.getLastPathSegment();
            if (fresh && what == FILE) {try {r.takePersistableUriPermission(u, flags & (Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_GRANT_WRITE_URI_PERMISSION));} catch (Exception e) {}}      // 分享来的留不住，不要紧：断了再选一次，照样接着抄
            if ("file".equals(u.getScheme())) {final File f = new File(u.getPath());name = f.getName();size = f.length();drop = f.canWrite();}
            else try (Cursor c = r.query(u, null, null, null, null)) {if (c != null && c.moveToFirst()) {
                final int n = c.getColumnIndex(OpenableColumns.DISPLAY_NAME), z = c.getColumnIndex(OpenableColumns.SIZE), k = c.getColumnIndex(DocumentsContract.Document.COLUMN_FLAGS);
                if (n >= 0 && c.getString(n) != null) name = c.getString(n);if (z >= 0) size = c.getLong(z);
                drop = k >= 0 && (c.getInt(k) & DocumentsContract.Document.FLAG_SUPPORTS_DELETE) != 0 && m.checkCallingOrSelfUriPermission(u, Intent.FLAG_GRANT_WRITE_URI_PERMISSION) == android.content.pm.PackageManager.PERMISSION_GRANTED;}} catch (Exception e) {}
            try {final ParcelFileDescriptor p = r.openFileDescriptor(u, "r");size = Math.max(size, p.getStatSize());fd = p.detachFd();} catch (Exception e) {log("打不开 " + e);}
            if (fd >= 0 && what == FILE) notes().edit().putString(FROM, u.toString()).apply();
            if (fd >= 0) back(what, fd, size, drop, name);else if (fresh) back(what, SHUT, 0, false, name);else {notes().edit().remove(FROM).apply();own();}
        });
    }
    /** 备份的 .hlsave 不能报成 zip：有的系统会替人把后缀改回去 */
    static String kind(String name) {return name.endsWith(".zip") ? "application/zip" : "application/octet-stream";}
    // ---------- 存档备份：写进“下载/小航海时代/存档备份”。系统的下载接口，不要权限，卸载了还在 ----------
    /** file 是本地那头出好的一份，抄一份过去，同名的盖掉。留哪几份问本地那头（carry.h 的 stale）。重装以后，从前那几份不归我们管了，看不见也删不掉，不去动 */
    void keep(String file, String name) {
        go(() -> {
            final ContentResolver r = m.getContentResolver();final Uri all = MediaStore.Downloads.getContentUri(MediaStore.VOLUME_EXTERNAL_PRIMARY);Uri fresh = null;
            try {
                final TreeMap<String, Uri> had = books(r, all);Uri u = had.get(name);final ContentValues v = new ContentValues();
                if (u == null) {v.put(MediaStore.MediaColumns.DISPLAY_NAME, name);v.put(MediaStore.MediaColumns.MIME_TYPE, kind(name));v.put(MediaStore.MediaColumns.RELATIVE_PATH, "Download/" + BOOKS);v.put(MediaStore.MediaColumns.IS_PENDING, 1);u = fresh = r.insert(all, v);}
                try (InputStream i = new FileInputStream(file); ParcelFileDescriptor p = r.openFileDescriptor(u, "rwt"); FileOutputStream o = new FileOutputStream(p.getFileDescriptor())) {i.transferTo(o);o.flush();p.getFileDescriptor().sync();}
                if (fresh != null) {v.clear();v.put(MediaStore.MediaColumns.IS_PENDING, 0);r.update(u, v, null, null);}
                had.put(name, u);for (String s : Sea.stale(had.keySet().toArray(new String[0]))) r.delete(had.get(s), null, null);Sea.kept(name, true);
            } catch (Exception e) {log("存档备份没放进“下载” " + e);if (fresh != null) try {r.delete(fresh, null, null);} catch (Exception x) {}Sea.kept(name, false);}
        });
    }
    /** “下载”里归我们管的那几份 */
    TreeMap<String, Uri> books(ContentResolver r, Uri all) {
        final TreeMap<String, Uri> o = new TreeMap<>();
        try (Cursor c = r.query(all, new String[]{MediaStore.MediaColumns._ID, MediaStore.MediaColumns.DISPLAY_NAME}, MediaStore.MediaColumns.RELATIVE_PATH + "=? AND " + MediaStore.MediaColumns.OWNER_PACKAGE_NAME + "=?", new String[]{"Download/" + BOOKS + "/", m.getPackageName()}, null)) {while (c != null && c.moveToNext()) o.put(c.getString(1), ContentUris.withAppendedId(all, c.getLong(0)));}return o;
    }
    // ---------- 晒船图：存进相册的“小航海时代”。系统的媒体库，不要权限 ----------
    void picture(String file) {
        go(() -> {
            final ContentResolver r = m.getContentResolver();Uri u = null;
            try {
                final ContentValues v = new ContentValues();v.put(MediaStore.MediaColumns.DISPLAY_NAME, new File(file).getName());v.put(MediaStore.MediaColumns.MIME_TYPE, "image/jpeg");v.put(MediaStore.MediaColumns.RELATIVE_PATH, "Pictures/小航海时代");v.put(MediaStore.MediaColumns.IS_PENDING, 1);
                u = r.insert(MediaStore.Images.Media.getContentUri(MediaStore.VOLUME_EXTERNAL_PRIMARY), v);
                try (InputStream i = new FileInputStream(file); OutputStream o = r.openOutputStream(u, "w")) {i.transferTo(o);}
                v.clear();v.put(MediaStore.MediaColumns.IS_PENDING, 0);r.update(u, v, null, null);Sea.pictured(true);
            } catch (Exception e) {log("图没存进相册 " + e);if (u != null) try {r.delete(u, null, null);} catch (Exception x) {}Sea.pictured(false);}
        });
    }
    // ---------- 发出去：弹系统的分享 ----------
    void share(String file, String title) {
        final File d = new File(m.getCacheDir(), "发出"), f = new File(d, new File(file).getName());d.mkdirs();final File[] old = d.listFiles();if (old != null) for (File x : old) x.delete();
        try (InputStream i = new FileInputStream(file); OutputStream o = new FileOutputStream(f)) {i.transferTo(o);} catch (Exception e) {log("没能拿出来分享 " + e);return;}
        final Uri u = new Uri.Builder().scheme("content").authority(m.getPackageName() + ".out").appendPath(f.getName()).build();final Intent i = new Intent(Intent.ACTION_SEND).setType(kind(f.getName())).putExtra(Intent.EXTRA_STREAM, u).putExtra(Intent.EXTRA_SUBJECT, title).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
        i.setClipData(ClipData.newRawUri(title, u));try {m.startActivity(Intent.createChooser(i, title).putExtra(Intent.EXTRA_EXCLUDE_COMPONENTS, new ComponentName[]{new ComponentName(m, Sea.class)}));} catch (Exception e) {log("分享弹不出来 " + e);}
    }
    // ---------- 系统的框，重开 ----------
    void ask(String words, String[] picks) {
        final AlertDialog.Builder b = new AlertDialog.Builder(m, android.R.style.Theme_Material_Light_Dialog_Alert).setMessage(words).setOnCancelListener(d -> Sea.answered(-1)).setPositiveButton(picks[0], (d, k) -> Sea.answered(0));
        if (picks.length > 1) b.setNegativeButton(picks[1], (d, k) -> Sea.answered(1));else b.setCancelable(false);if (picks.length > 2) b.setNeutralButton(picks[2], (d, k) -> Sea.answered(2));b.show();
    }
    /** 显卡起不来，说一句再退。old：显卡太老，没有办法；不然就是眼下还没弄好，请 TA 发日志，“发日志”按了框还在。字是作者 2026-12-27 定的，别叫人去更新系统：查过，更新了也没用 */
    void unfit(boolean old) {
        final AlertDialog.Builder a = new AlertDialog.Builder(m, android.R.style.Theme_Material_Light_Dialog_Alert).setMessage(old ? "这部手机的显卡太老，跑不了这个游戏。" : "这部手机的显卡，游戏眼下还用不了。请把日志发给我们，我们接着想办法。").setCancelable(false).setPositiveButton("关掉", (d, k) -> {Sea.sorry(0);m.finishAndRemoveTask();Runtime.getRuntime().exit(0);});
        if (!old) a.setNegativeButton("发日志", null);final AlertDialog b = a.create();b.show();if (!old) b.getButton(DialogInterface.BUTTON_NEGATIVE).setOnClickListener(v -> Sea.sorry(1));
    }
    /** 关掉自己再打开。先请系统开一个新的，再退：系统会起一个新的进程来接 */
    void reopen() {m.startActivity(Intent.makeRestartActivityTask(new ComponentName(m, Sea.class)));Runtime.getRuntime().exit(0);}
    /** 分享时别的应用来取文件的那扇窗。只给 cache/发出/ 里的，只读，分享时一份一份地许 */
    public static final class Out extends ContentProvider {
        File of(Uri u) throws FileNotFoundException {final File f = new File(new File(getContext().getCacheDir(), "发出"), new File("/" + u.getLastPathSegment()).getName());if (!f.isFile()) throw new FileNotFoundException(u.toString());return f;}
        @Override public boolean onCreate() {return true;}
        @Override public Cursor query(Uri u, String[] p, String s, String[] a, String o) {
            final String[] c = p != null ? p : new String[]{OpenableColumns.DISPLAY_NAME, OpenableColumns.SIZE};final android.database.MatrixCursor m = new android.database.MatrixCursor(c);
            try {final File f = of(u);final Object[] r = new Object[c.length];for (int i = 0; i < c.length; i++) r[i] = c[i].equals(OpenableColumns.DISPLAY_NAME) ? f.getName() : c[i].equals(OpenableColumns.SIZE) ? (Object) f.length() : null;m.addRow(r);} catch (FileNotFoundException e) {}return m;
        }
        @Override public ParcelFileDescriptor openFile(Uri u, String mode) throws FileNotFoundException {if (!mode.equals("r")) throw new FileNotFoundException("只读");return ParcelFileDescriptor.open(of(u), ParcelFileDescriptor.MODE_READ_ONLY);}
        @Override public String getType(Uri u) {return kind(String.valueOf(u.getLastPathSegment()));}
        @Override public Uri insert(Uri u, ContentValues v) {return null;}@Override public int delete(Uri u, String s, String[] a) {return 0;}@Override public int update(Uri u, ContentValues v, String s, String[] a) {return 0;}
    }
}
