package app.gtr2launcher;
import android.app.*; import android.content.*; import android.content.pm.*; import android.database.Cursor;
import android.net.Uri; import android.os.Bundle; import android.provider.DocumentsContract; import android.view.View;
import android.widget.*; import java.io.*; import java.util.*;

public class Main extends Activity {
    SharedPreferences p; TextView status;
    public void onCreate(Bundle b) {
        super.onCreate(b); p = getSharedPreferences("c", 0);
        LinearLayout l = new LinearLayout(this); l.setOrientation(1); l.setPadding(48, 96, 48, 48);
        TextView t = new TextView(this); t.setText("GTR2 Launcher"); t.setTextSize(30); l.addView(t);
        add(l, "JOGAR (abrir Winlator)", new Runnable() { public void run() { play(); } });
        add(l, "Escolher o app do Winlator", new Runnable() { public void run() { choose(); } });
        add(l, "Visualizador nativo (texturas)", new Runnable() { public void run() { viewer(); } });
        add(l, "1. Escolher a pasta do GTR2", new Runnable() { public void run() {
            startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE), 1); } });
        add(l, "2. Instalar/atualizar o port", new Runnable() { public void run() { port(); } });
        add(l, "3. Instalar mod (.zip ou .7z)", new Runnable() { public void run() {
            if (p.getString("dir", null) == null) { say("Escolha primeiro a pasta do GTR2."); return; }
            startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("*/*"), 2); } });
        status = new TextView(this); status.setTextSize(16); l.addView(status);
        ScrollView s = new ScrollView(this); s.addView(l); setContentView(s);
    }
    void add(LinearLayout l, String text, final Runnable r) {
        Button b = new Button(this); b.setText(text);
        b.setOnClickListener(new View.OnClickListener() { public void onClick(View v) { r.run(); } });
        l.addView(b);
    }
    void say(String m) { status.setText(m); }
    void play() {
        String pkg = p.getString("pkg", null);
        Intent i = pkg == null ? null : getPackageManager().getLaunchIntentForPackage(pkg);
        if (i == null) choose(); else startActivity(i);
    }
    void viewer() {
        Intent i = getPackageManager().getLaunchIntentForPackage("br.opengtr2");
        if (i == null) say("Instale antes o app Open-GTR2."); else startActivity(i);
    }
    void choose() {
        final PackageManager m = getPackageManager();
        final List<ResolveInfo> a = m.queryIntentActivities(new Intent(Intent.ACTION_MAIN).addCategory(Intent.CATEGORY_LAUNCHER), 0);
        Collections.sort(a, new ResolveInfo.DisplayNameComparator(m));
        CharSequence[] n = new CharSequence[a.size()];
        for (int i = 0; i < n.length; i++) n[i] = a.get(i).loadLabel(m);
        new AlertDialog.Builder(this).setTitle("Qual é o seu Winlator?").setItems(n, new DialogInterface.OnClickListener() {
            public void onClick(DialogInterface d, int w) { p.edit().putString("pkg", a.get(w).activityInfo.packageName).apply(); say("Winlator salvo."); }
        }).show();
    }
    Uri child(Uri tree, Uri parent, String name) {
        Uri q = DocumentsContract.buildChildDocumentsUriUsingTree(tree, DocumentsContract.getDocumentId(parent));
        Cursor c = getContentResolver().query(q, new String[] {"document_id", "_display_name"}, null, null, null);
        try { while (c != null && c.moveToNext()) if (name.equalsIgnoreCase(c.getString(1))) return DocumentsContract.buildDocumentUriUsingTree(tree, c.getString(0)); }
        finally { if (c != null) c.close(); }
        return null;
    }
    protected void onActivityResult(int req, int res, Intent d) {
        if (res != RESULT_OK || d == null) return;
        try {
            if (req == 1) {
                Uri tree = d.getData();
                Uri root = DocumentsContract.buildDocumentUriUsingTree(tree, DocumentsContract.getTreeDocumentId(tree));
                if (child(tree, root, "GTR2.exe") == null) { say("Essa pasta não tem o GTR2.exe."); return; }
                getContentResolver().takePersistableUriPermission(tree, 3);
                p.edit().putString("dir", tree.toString()).apply(); say("Pasta do GTR2 salva.");
            } else install(d.getData());
        } catch (Exception e) { say("Erro: " + e.getMessage()); }
    }
    void port() {
        if (p.getString("dir", null) == null) { say("Escolha primeiro a pasta do GTR2."); return; }
        say("Copiando o port, aguarde...");
        new Thread() { public void run() {
            String m = "Port instalado. No Winlator, abra o GTR2_port.exe.";
            try {
                Uri tree = Uri.parse(p.getString("dir", null));
                copy("", tree, DocumentsContract.buildDocumentUriUsingTree(tree, DocumentsContract.getTreeDocumentId(tree)));
            } catch (Exception e) { m = "Falha: " + e.getMessage(); }
            final String msg = m; runOnUiThread(new Runnable() { public void run() { say(msg); } });
        } }.start();
    }
    Uri folder(Uri tree, Uri parent, String name) throws Exception {
        Uri d = child(tree, parent, name);
        if (d == null) d = DocumentsContract.createDocument(getContentResolver(), parent, DocumentsContract.Document.MIME_TYPE_DIR, name);
        if (d == null) throw new IOException("não criei a pasta " + name);
        return d;
    }
    // Keeps the game's own file in GTR2_backup/<path> before the port overwrites it. A copy that fails is removed
    // and stops the installation; an existing copy is never written over.
    void backup(Uri tree, String path, String name, Uri old) throws Exception {
        Uri d = folder(tree, DocumentsContract.buildDocumentUriUsingTree(tree, DocumentsContract.getTreeDocumentId(tree)), "GTR2_backup");
        if (!path.isEmpty()) for (String part : path.split("/")) d = folder(tree, d, part);
        if (child(tree, d, name) != null) return;
        Uri to = DocumentsContract.createDocument(getContentResolver(), d, "application/octet-stream", name);
        if (to == null) throw new IOException("não criei o backup de " + name);
        boolean done = false;
        try (InputStream in = getContentResolver().openInputStream(old); OutputStream out = getContentResolver().openOutputStream(to, "wt")) {
            byte[] buf = new byte[65536]; int n; while ((n = in.read(buf)) > 0) out.write(buf, 0, n);
            done = true;
        } finally {
            if (!done) DocumentsContract.deleteDocument(getContentResolver(), to);
        }
    }
    void copy(String path, Uri tree, Uri dir) throws Exception {
        for (String name : getAssets().list(path)) {
            String src = path.isEmpty() ? name : path + "/" + name;
            if (path.isEmpty() && (name.equals("images") || name.equals("webkit"))) continue;
            Uri old = child(tree, dir, name);
            if (getAssets().list(src).length > 0) {
                copy(src, tree, old != null ? old : DocumentsContract.createDocument(getContentResolver(), dir, DocumentsContract.Document.MIME_TYPE_DIR, name));
                continue;
            }
            if (name.equalsIgnoreCase("GTR2.exe")) continue;
            String key = "port:" + tree + "/" + src; // a file the port already wrote is not the game's
            if (old != null && !p.getBoolean(key, false)) backup(tree, path, name, old);
            Uri to = old != null ? old : DocumentsContract.createDocument(getContentResolver(), dir, "application/octet-stream", name);
            p.edit().putBoolean(key, true).commit();
            try (InputStream in = getAssets().open(src); OutputStream out = getContentResolver().openOutputStream(to, "wt")) {
                byte[] buf = new byte[65536]; int n; while ((n = in.read(buf)) > 0) out.write(buf, 0, n);
            }
        }
    }
    void install(final Uri from) throws Exception {
        Cursor c = getContentResolver().query(from, new String[] {"_display_name"}, null, null, null);
        c.moveToFirst(); final String name = c.getString(0); c.close();
        if (!name.toLowerCase(Locale.ROOT).matches(".*\\.(zip|7z)")) { say("Use um arquivo .zip ou .7z."); return; }
        Uri tree = Uri.parse(p.getString("dir", null));
        Uri root = DocumentsContract.buildDocumentUriUsingTree(tree, DocumentsContract.getTreeDocumentId(tree));
        Uri mods = child(tree, root, "Mods");
        if (mods == null) mods = DocumentsContract.createDocument(getContentResolver(), root, DocumentsContract.Document.MIME_TYPE_DIR, "Mods");
        if (child(tree, mods, name) != null) { say("Já existe um mod com esse nome."); return; }
        final Uri to = DocumentsContract.createDocument(getContentResolver(), mods, "application/octet-stream", name);
        say("Copiando " + name + "...");
        new Thread() { public void run() {
            String m = "Mod instalado: " + name;
            try (InputStream in = getContentResolver().openInputStream(from); OutputStream out = getContentResolver().openOutputStream(to)) {
                byte[] buf = new byte[65536]; int n; while ((n = in.read(buf)) > 0) out.write(buf, 0, n);
            } catch (Exception e) { m = "Falha ao copiar: " + e.getMessage(); }
            final String msg = m; runOnUiThread(new Runnable() { public void run() { say(msg); } });
        } }.start();
    }
}
