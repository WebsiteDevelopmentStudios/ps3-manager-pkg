package dev.website.ps3toolkit;

import android.app.Activity;
import android.os.Bundle;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.RectF;
import android.view.MotionEvent;
import android.view.View;
import android.view.Window;
import android.view.WindowManager;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.TextView;
import android.widget.Button;
import android.view.Gravity;
import java.net.DatagramPacket;
import java.net.DatagramSocket;
import java.net.InetAddress;
import java.nio.charset.StandardCharsets;
import java.util.Locale;
import java.util.concurrent.Executors;
import java.util.concurrent.ScheduledExecutorService;
import java.util.concurrent.TimeUnit;

public class MainActivity extends Activity {
    private EditText addressField;
    private TextView status;
    private ControllerView controller;
    private String host = "";
    private int port = 9021;
    private ScheduledExecutorService sender;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        getWindow().requestFeature(Window.FEATURE_NO_TITLE);
        getWindow().setFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN, WindowManager.LayoutParams.FLAG_FULLSCREEN);
        showConnectScreen();
    }

    private void showConnectScreen() {
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setGravity(Gravity.CENTER);
        root.setPadding(32, 28, 32, 28);
        root.setBackgroundColor(Color.rgb(17, 18, 21));

        TextView title = new TextView(this);
        title.setText("PS3 MOBILE CONTROLLER");
        title.setTextColor(Color.WHITE);
        title.setTextSize(23);
        title.setGravity(Gravity.CENTER);
        root.addView(title);

        TextView hint = new TextView(this);
        hint.setText("Enter the IP address shown by the PS3 connection screen.");
        hint.setTextColor(Color.LTGRAY);
        hint.setGravity(Gravity.CENTER);
        hint.setPadding(0, 14, 0, 22);
        root.addView(hint);

        addressField = new EditText(this);
        addressField.setSingleLine(true);
        addressField.setHint("192.168.1.100");
        addressField.setTextColor(Color.WHITE);
        addressField.setHintTextColor(Color.GRAY);
        addressField.setTextSize(18);
        root.addView(addressField, new LinearLayout.LayoutParams(320, 58));

        Button connect = new Button(this);
        connect.setText("CONNECT");
        root.addView(connect);
        status = new TextView(this);
        status.setTextColor(Color.LTGRAY);
        status.setGravity(Gravity.CENTER);
        status.setPadding(0, 16, 0, 0);
        root.addView(status);

        connect.setOnClickListener(v -> {
            String candidate = addressField.getText().toString().trim();
            if (candidate.isEmpty()) { status.setText("Enter your PS3 IP address."); return; }
            host = candidate;
            controller = new ControllerView();
            setContentView(controller);
            startSender();
        });
        setContentView(root);
    }

    private void startSender() {
        if (sender != null) sender.shutdownNow();
        sender = Executors.newSingleThreadScheduledExecutor();
        sender.scheduleAtFixedRate(() -> {
            ControllerView view = controller;
            if (view == null || host.isEmpty()) return;
            String packet = view.packet();
            try (DatagramSocket socket = new DatagramSocket()) {
                byte[] bytes = packet.getBytes(StandardCharsets.UTF_8);
                socket.send(new DatagramPacket(bytes, bytes.length, InetAddress.getByName(host), port));
            } catch (Exception ignored) { }
        }, 0, 33, TimeUnit.MILLISECONDS);
    }

    @Override protected void onDestroy() {
        if (sender != null) sender.shutdownNow();
        super.onDestroy();
    }

    private final class ControllerView extends View {
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        private float lx, ly, rx, ry;
        private int leftPointer = -1, rightPointer = -1;
        private int buttons = 0;
        private float leftBaseX, leftBaseY, rightBaseX, rightBaseY, radius;

        ControllerView() { super(MainActivity.this); setLayerType(View.LAYER_TYPE_HARDWARE, null); }

        private float clamp(float v) { return Math.max(-1f, Math.min(1f, v)); }
        private void stick(int id, float x, float y, float cx, float cy) {
            float dx = (x - cx) / radius, dy = (y - cy) / radius;
            float len = (float)Math.sqrt(dx * dx + dy * dy);
            if (len > 1f) { dx /= len; dy /= len; }
            if (id == 0) { lx = clamp(dx); ly = clamp(dy); }
            else { rx = clamp(dx); ry = clamp(dy); }
        }
        private void release(int id) {
            if (id == 0) { leftPointer = -1; lx = ly = 0; }
            else { rightPointer = -1; rx = ry = 0; }
        }

        String packet() {
            return String.format(Locale.US,
                "{\"v\":1,\"lx\":%.3f,\"ly\":%.3f,\"rx\":%.3f,\"ry\":%.3f,\"buttons\":%d}",
                lx, ly, rx, ry, buttons);
        }

        @Override protected void onDraw(Canvas c) {
            float w = getWidth(), h = getHeight();
            leftBaseX = w * .19f; leftBaseY = h * .72f;
            rightBaseX = w * .81f; rightBaseY = h * .72f;
            radius = Math.min(h * .19f, w * .105f);
            c.drawColor(Color.rgb(17,18,21));
            p.setColor(Color.rgb(29,31,35)); c.drawRoundRect(new RectF(12,12,w-12,h-12),28,28,p);
            p.setColor(Color.rgb(43,45,50)); c.drawRoundRect(new RectF(24,22,w-24,h*.19f),22,22,p);
            p.setColor(Color.rgb(235,235,238)); p.setTextSize(20); p.setTextAlign(Paint.Align.CENTER);
            c.drawText("PS3 MOBILE CONTROLLER", w/2, h*.105f, p);
            p.setTextSize(12); p.setColor(Color.rgb(150,154,162));
            c.drawText("DUAL ANALOG  •  WI-FI LINK", w/2, h*.155f, p);

            drawShoulder(c, w*.12f, h*.27f, "L1 / L2");
            drawShoulder(c, w*.88f, h*.27f, "R1 / R2");
            drawButton(c,w*.43f,h*.105f,22,"SELECT");
            drawButton(c,w*.57f,h*.105f,22,"START");

            // D-pad
            drawButton(c,w*.19f,h*.39f,23,"▲");
            drawButton(c,w*.19f,h*.53f,23,"▼");
            drawButton(c,w*.12f,h*.46f,23,"◀");
            drawButton(c,w*.26f,h*.46f,23,"▶");

            // Face buttons
            drawButton(c,w*.81f,h*.39f,25,"△");
            drawButton(c,w*.88f,h*.51f,25,"○");
            drawButton(c,w*.74f,h*.51f,25,"□");
            drawButton(c,w*.81f,h*.63f,25,"×");

            drawStick(c,leftBaseX,leftBaseY,lx,ly,"L");
            drawStick(c,rightBaseX,rightBaseY,rx,ry,"R");
            p.setColor(Color.rgb(125,130,138)); p.setTextSize(12);
            c.drawText("MOVE",leftBaseX,h*.96f,p);
            c.drawText("LOOK",rightBaseX,h*.96f,p);
        }

        private void drawShoulder(Canvas c,float x,float y,String text) {
            p.setColor(Color.rgb(55,58,64)); c.drawRoundRect(new RectF(x-58,y-20,x+58,y+20),14,14,p);
            p.setColor(Color.WHITE); p.setTextSize(13); p.setTextAlign(Paint.Align.CENTER); c.drawText(text,x,y+5,p);
        }
        private void drawButton(Canvas c,float x,float y,float r,String text) {
            p.setColor(Color.rgb(57,60,67)); c.drawCircle(x,y,r,p);
            p.setStyle(Paint.Style.STROKE); p.setStrokeWidth(2); p.setColor(Color.rgb(103,108,118)); c.drawCircle(x,y,r,p); p.setStyle(Paint.Style.FILL);
            p.setColor(Color.rgb(244,244,246)); p.setTextSize(text.length()>2?10:20); p.setTextAlign(Paint.Align.CENTER); c.drawText(text,x,y+7,p);
        }
        private void drawStick(Canvas c,float x,float y,float dx,float dy,String label) {
            p.setColor(Color.rgb(44,47,53)); c.drawCircle(x,y,radius,p);
            p.setStyle(Paint.Style.STROKE); p.setStrokeWidth(2); p.setColor(Color.rgb(91,96,106)); c.drawCircle(x,y,radius,p); p.setStyle(Paint.Style.FILL);
            p.setColor(Color.rgb(83,88,98)); c.drawCircle(x+dx*radius,y+dy*radius,radius*.39f,p);
            p.setColor(Color.rgb(215,217,222)); c.drawCircle(x+dx*radius,y+dy*radius,radius*.22f,p);
            p.setColor(Color.rgb(130,135,144)); p.setTextSize(11); p.setTextAlign(Paint.Align.CENTER); c.drawText(label,x,y+radius+17,p);
        }

        @Override public boolean onTouchEvent(MotionEvent e) {
            int action = e.getActionMasked();
            int index = e.getActionIndex();
            int id = e.getPointerId(index);
            float x = e.getX(index), y = e.getY(index), w = getWidth(), h = getHeight();
            if (action == MotionEvent.ACTION_DOWN || action == MotionEvent.ACTION_POINTER_DOWN) {
                if (x < w*.42f && y > h*.55f && leftPointer == -1) leftPointer = id;
                else if (x > w*.58f && y > h*.55f && rightPointer == -1) rightPointer = id;
                else {
                    if (x < w*.34f && y < h*.56f) buttons |= (y < h*.43f ? 1 : y > h*.50f ? 2 : x < w*.19f ? 4 : 8);
                    else if (x > w*.66f && y < h*.72f) buttons |= (y < h*.45f ? 16 : x > w*.82f ? 32 : 64);
                    else if (y < h*.20f) buttons |= x < w*.5f ? 128 : 256;
                    else if (y < h*.34f) buttons |= x < w*.5f ? 512 : 1024;
                }
            }
            if (action == MotionEvent.ACTION_MOVE) {
                for (int i=0;i<e.getPointerCount();i++) {
                    int pid=e.getPointerId(i);
                    if (pid==leftPointer) stick(0,e.getX(i),e.getY(i),leftBaseX,leftBaseY);
                    if (pid==rightPointer) stick(1,e.getX(i),e.getY(i),rightBaseX,rightBaseY);
                }
            } else if (action == MotionEvent.ACTION_UP || action == MotionEvent.ACTION_POINTER_UP || action == MotionEvent.ACTION_CANCEL) {
                if (id==leftPointer) release(0);
                if (id==rightPointer) release(1);
                if (action==MotionEvent.ACTION_UP || action==MotionEvent.ACTION_CANCEL) buttons=0;
            }
            invalidate();
            return true;
        }
    }
}