package ru.mirea.tour.pico;

import android.app.NativeActivity;
import android.graphics.*;
import android.util.Log;
import android.widget.Toast;
import java.io.*;
import java.util.UUID;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

public final class TourActivity extends NativeActivity {
    static { System.loadLibrary("openxr_loader"); System.loadLibrary("tour"); }
    static final String[][] rooms={{"Прихожая","Кухня-гостиная","Спальня","Санузел"},
        {"Прихожая","Кухня-гостиная","Спальная зона","Санузел","Балкон"}};
    static final String[][] ids={{"hall","kitchen","bedroom","bath"},
        {"hall27","living27","sleep27","bath27","balcony27"}};
    static final String[][] styles={{"Светлая","Дерево","Графит"},{"Мел","Лён","Камень"}};
    static final String[][] keys={{"light","wood","dark"},{"basic","linen","mineral"}};
    final ExecutorService io=Executors.newSingleThreadExecutor();
    String session;
    long start;
    public void event(int action,int flat,int room,int style) {
        long now=android.os.SystemClock.elapsedRealtime();
        if (session==null) {session=UUID.randomUUID().toString(); start=now;}
        String row=session+";"+((now-start)/1000)+";"+
            (action==2?"END;;":(action==1?"SELECT_FINISH;":"ENTER_ROOM;")+ids[flat][room]+";"+
             (action==1?keys[flat][style]:""))+"\n";
        if(action==2) session=null;
        io.execute(()->{
            File dir=getExternalFilesDir(null);
            if(dir==null)dir=getFilesDir();
            try(FileOutputStream s=new FileOutputStream(new File(dir,flat==0?"K-12.csv":"K-27.csv"),true)){
                s.write(row.getBytes(java.nio.charset.StandardCharsets.UTF_8));
            }catch(IOException e){Log.w("ApartmentTour","Local CSV",e);}
        });
    }
    public void failure(final String msg) {
        runOnUiThread(()->Toast.makeText(this,"OpenXR • "+msg,Toast.LENGTH_LONG).show());
    }
    public int[] hud(int apt,int room,int style,int hover){
        Bitmap img=Bitmap.createBitmap(1280,288,Bitmap.Config.ARGB_8888);
        Canvas c=new Canvas(img);
        int accent=apt==0?0xffefb18a:0xff9ed5c8;
        c.drawColor(0xff152628);
        Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
        p.setColor(accent); p.setTextSize(41); p.setFakeBoldText(true);
        c.drawText((apt==0?"К-12":"К-27")+"    /    "+rooms[apt][room],32,55,p);
        p.setTextAlign(Paint.Align.RIGHT);p.setTextSize(32);p.setFakeBoldText(false);
        p.setColor(0xfff0eee3);
        c.drawText("Отделка  •  "+styles[apt][style],1248,53,p);
        p.setTextAlign(Paint.Align.CENTER);p.setTextSize(28);
        c.drawText("Наведите точку поворотом головы и удерживайте 1,5 секунды",640,106,p);
        String[] main={"Дальше","Отделка",apt==0?"В К-27":"В К-12","Завершить"};
        String[] sub={rooms[apt][(room+1)%rooms[apt].length],styles[apt][(style+1)%3],
            apt==0?"Студия":"Квартира","Выйти из тура"};
        for(int i=0;i<4;i++){
            int x=i*320;
            p.setColor(hover==i?accent:0xff2a4042);
            c.drawRoundRect(x+10,134,x+310,275,14,14,p);
            p.setColor(hover==i?0xff152628:0xfffcf9f0);p.setTextSize(37);p.setFakeBoldText(true);
            c.drawText(main[i],x+160,194,p);
            p.setTextSize(28);p.setFakeBoldText(false);
            c.drawText(sub[i],x+160,241,p);
        }
        int[] pixels=new int[1280*288];
        img.getPixels(pixels,0,1280,0,0,1280,288); img.recycle();
        return pixels;
    }
    @Override protected void onDestroy(){super.onDestroy();io.shutdown();}
}
