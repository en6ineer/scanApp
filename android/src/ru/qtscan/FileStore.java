package ru.qtscan;

import android.content.ContentResolver;
import android.content.Context;
import android.content.Intent;
import android.database.Cursor;
import android.net.Uri;
import android.provider.DocumentsContract;
import android.provider.DocumentsContract.Document;
import android.util.Log;

import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.io.OutputStream;

// Работа с файлами в папке из системного диалога (Storage Access Framework).
// На Android 11+ по обычному пути туда писать нельзя
public class FileStore {

    private static final String TAG = "QTScanFileStore";

    // Закрепить право на папку навсегда. false - система не дала.
    public static boolean persist(Context context, String treeUri) {
        try {
            final int flags = Intent.FLAG_GRANT_READ_URI_PERMISSION
                            | Intent.FLAG_GRANT_WRITE_URI_PERMISSION;
            context.getContentResolver().takePersistableUriPermission(Uri.parse(treeUri), flags);
            return true;
        } catch (Exception e) {
            Log.w(TAG, "не удалось закрепить доступ к " + treeUri, e);
            return false;
        }
    }

    // Создать файл в папке и записать в него данные.
    // Возвращает адрес созданного файла или null при ошибке.
    public static String write(Context context, String treeUri, String name, String mime, byte[] data) {
        OutputStream out = null;
        try {
            final ContentResolver resolver = context.getContentResolver();
            final Uri tree = Uri.parse(treeUri);
            final Uri dir = DocumentsContract.buildDocumentUriUsingTree(
                    tree, DocumentsContract.getTreeDocumentId(tree));

            final Uri file = DocumentsContract.createDocument(resolver, dir, mime, name);
            if (file == null)
                return null;

            out = resolver.openOutputStream(file, "w");
            if (out == null)
                return null;
            out.write(data);
            out.flush();
            return file.toString();
        } catch (Exception e) {
            Log.w(TAG, "не удалось записать " + name + " в " + treeUri, e);
            return null;
        } finally {
            if (out != null) {
                try { out.close(); } catch (Exception ignored) { }
            }
        }
    }

    // Перезаписать существующий файл целиком. false - ошибка (например,
    // файл удалили или доступ к папке пропал).
    public static boolean overwrite(Context context, String fileUri, byte[] data) {
        OutputStream out = null;
        try {
            // "wt" - запись с обрезкой: без "t" хвост старого, более длинного
            // содержимого остался бы в файле.
            out = context.getContentResolver().openOutputStream(Uri.parse(fileUri), "wt");
            if (out == null)
                return false;
            out.write(data);
            out.flush();
            return true;
        } catch (Exception e) {
            Log.w(TAG, "не удалось перезаписать " + fileUri, e);
            return false;
        } finally {
            if (out != null) {
                try { out.close(); } catch (Exception ignored) { }
            }
        }
    }

    // Файлы в папке (без вложенных папок). По строке на файл:
    //   имя \t адрес \t изменён (мс) \t размер
    // null - папка недоступна.
    public static String list(Context context, String treeUri) {
        final String[] columns = {
            Document.COLUMN_DOCUMENT_ID,
            Document.COLUMN_DISPLAY_NAME,
            Document.COLUMN_LAST_MODIFIED,
            Document.COLUMN_SIZE,
            Document.COLUMN_MIME_TYPE
        };
        Cursor cursor = null;
        try {
            final Uri tree = Uri.parse(treeUri);
            final Uri children = DocumentsContract.buildChildDocumentsUriUsingTree(
                    tree, DocumentsContract.getTreeDocumentId(tree));

            cursor = context.getContentResolver().query(children, columns, null, null, null);
            if (cursor == null)
                return null;

            final StringBuilder out = new StringBuilder();
            while (cursor.moveToNext()) {
                if (Document.MIME_TYPE_DIR.equals(cursor.getString(4)))
                    continue;
                final Uri file = DocumentsContract.buildDocumentUriUsingTree(tree, cursor.getString(0));
                out.append(cursor.getString(1)).append('\t')
                   .append(file.toString()).append('\t')
                   .append(cursor.isNull(2) ? 0 : cursor.getLong(2)).append('\t')
                   .append(cursor.isNull(3) ? 0 : cursor.getLong(3)).append('\n');
            }
            return out.toString();
        } catch (Exception e) {
            Log.w(TAG, "не удалось прочитать папку " + treeUri, e);
            return null;
        } finally {
            if (cursor != null)
                cursor.close();
        }
    }

    // Прочитать файл целиком. null - ошибка.
    public static byte[] read(Context context, String fileUri) {
        InputStream in = null;
        try {
            in = context.getContentResolver().openInputStream(Uri.parse(fileUri));
            if (in == null)
                return null;
            final ByteArrayOutputStream out = new ByteArrayOutputStream();
            final byte[] buffer = new byte[16384];
            int n;
            while ((n = in.read(buffer)) != -1)
                out.write(buffer, 0, n);
            return out.toByteArray();
        } catch (Exception e) {
            Log.w(TAG, "не удалось прочитать " + fileUri, e);
            return null;
        } finally {
            if (in != null) {
                try { in.close(); } catch (Exception ignored) { }
            }
        }
    }
}
