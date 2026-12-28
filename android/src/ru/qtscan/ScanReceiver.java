package ru.qtscan;

import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.os.Build;
import android.os.Bundle;
import android.util.Log;

// Приёмник штрихкодов от службы сканирования ТСД.
//
// Сканер ТСД в режиме "Output to broadcast" рассылает системное сообщение
// (broadcast) со считанным кодом внутри. Имя сообщения и ключ, под которым
// лежит код, у каждого производителя свои - поэтому список имён приходит из
// настроек приложения, а код внутри ищется по нескольким известным ключам
// и, если не нашёлся, - по всем строковым полям сообщения.
//
// Mertech MovFast S40/S45/S55 (служба XCheng):
//   action = com.xcheng.scanner.action.BARCODE_DECODING_BROADCAST
//   key    = EXTRA_BARCODE_DECODING_DATA
//
// Зарегистрирован динамически из C++ (controller/ScanBroadcast.cpp), а не в
// манифесте: манифестные приёмники не получают неявные broadcast'ы на Android 8+.
public class ScanReceiver extends BroadcastReceiver {

    private static final String TAG = "QTScanReceiver";

    // Реализовано в C++ (controller/ScanBroadcast.cpp).
    public static native void onBarcode(String code, String action, String key);

    private static ScanReceiver instance = null;
    // Ключ из настроек приложения - пробуется первым.
    private static String preferredKey = "";

    // Известные ключи разных производителей, в порядке приоритета.
    private static final String[] KNOWN_KEYS = {
        "EXTRA_BARCODE_DECODING_DATA",    // XCheng (Mertech MovFast)
        "EXTRA_BARCODE_DECODING_SYMBOL",  // он же, в части документации
        "scannerdata",                    // Mertech Seuic
        "barcode_string",                 // Seuic / Urovo / Chainway
        "barcode",
        "SCAN_BARCODE1",                  // Newland
        "data",
        "value",
        "scan_result",
        "scannerDataStr"
    };

    // Поля, которые кодом быть не могут: это тип символики, длина и прочее.
    private static boolean isServiceKey(String key) {
        final String k = key.toLowerCase();
        return k.contains("type") || k.contains("symbology") || k.contains("codetype")
            || k.contains("length") || k.contains("time");
    }

    public static synchronized void register(Context rawContext, String actionList, String key) {
        if (rawContext == null)
            return;

        // Application-контекст, а не activity: иначе при закрытии экрана
        // Android отрапортует об утёкшем приёмнике (IntentReceiverLeaked).
        final Context context = rawContext.getApplicationContext();

        unregister(context);

        preferredKey = key == null ? "" : key.trim();

        IntentFilter filter = new IntentFilter();
        int added = 0;
        for (String action : actionList.split("[\\n;,]")) {
            final String a = action.trim();
            if (!a.isEmpty()) {
                filter.addAction(a);
                ++added;
            }
        }
        if (added == 0) {
            Log.w(TAG, "список broadcast-имён пуст, приёмник не зарегистрирован");
            return;
        }
        // Некоторые службы сканирования добавляют категорию DEFAULT. В фильтре
        // она лишней не будет: сообщение без категорий матчится всё равно.
        filter.addCategory(Intent.CATEGORY_DEFAULT);

        instance = new ScanReceiver();
        // Android 13+ требует явно сказать, что сообщение придёт извне.
        if (Build.VERSION.SDK_INT >= 33)
            context.registerReceiver(instance, filter, Context.RECEIVER_EXPORTED);
        else
            context.registerReceiver(instance, filter);

        Log.i(TAG, "приёмник зарегистрирован, имён: " + added + ", ключ: " + preferredKey);
    }

    public static synchronized void unregister(Context rawContext) {
        if (instance == null || rawContext == null)
            return;
        try {
            rawContext.getApplicationContext().unregisterReceiver(instance);
        } catch (IllegalArgumentException ignored) {
            // не был зарегистрирован - ничего страшного
        }
        instance = null;
    }

    @Override
    public void onReceive(Context context, Intent intent) {
        if (intent == null)
            return;

        final String action = intent.getAction() == null ? "" : intent.getAction();
        final Bundle extras = intent.getExtras();
        if (extras == null)
            return;

        // 1. Ключ из настроек.
        if (!preferredKey.isEmpty()) {
            final String value = asString(extra(extras, preferredKey));
            if (value != null) {
                onBarcode(value, action, preferredKey);
                return;
            }
        }

        // 2. Известные ключи производителей.
        for (String key : KNOWN_KEYS) {
            final String value = asString(extra(extras, key));
            if (value != null) {
                onBarcode(value, action, key);
                return;
            }
        }

        // 3. Не угадали - берём первое непустое строковое поле, пропуская
        //    служебные (тип кода, длина). Так работает с незнакомыми ТСД.
        for (String key : extras.keySet()) {
            if (isServiceKey(key))
                continue;
            final String value = asString(extra(extras, key));
            if (value != null) {
                onBarcode(value, action, key);
                return;
            }
        }

        Log.w(TAG, "в сообщении " + action + " код не найден, поля: " + extras.keySet());
    }

    // Тип поля заранее неизвестен (String, byte[], char[] - зависит от
    // производителя), поэтому нужен нетипизированный Bundle.get(). Он помечен
    // устаревшим с API 33, но замены "достать что угодно" нет.
    @SuppressWarnings("deprecation")
    private static Object extra(Bundle extras, String key) {
        return extras.get(key);
    }

    // Код может приехать строкой или массивом байт.
    private static String asString(Object raw) {
        String value = null;
        if (raw instanceof String)
            value = (String) raw;
        else if (raw instanceof byte[])
            value = new String((byte[]) raw);
        else if (raw instanceof char[])
            value = new String((char[]) raw);

        if (value == null || value.trim().isEmpty())
            return null;
        return value;
    }
}
