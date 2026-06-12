#include <opencv2/opencv.hpp>
#include <iostream>
#include <cstdlib>

using namespace cv;
using namespace std;

struct Boton{ Rect area;string texto;string comando;};
vector<Boton> botones;
void ejecutarPrograma(string cmd)
{
    string comando = "./" + cmd + " &";
    system(comando.c_str());
}

void mouseCallback(
    int event,
    int x,
    int y,
    int flags,
    void* userdata
)
{
    if(event != EVENT_LBUTTONDOWN)
        return;
    for(auto &b : botones)
    {
        if(b.area.contains(Point(x,y)))
        {
            cout << "Ejecutando: "<< b.comando<< endl;
            ejecutarPrograma(b.comando);
        }
    }
}

int main()
{
    Mat menu(700,1000,CV_8UC3,Scalar(35,35,35));

    botones.push_back({Rect(50,120,250,80),"SACAR FOTOS","principal.bin"});

    botones.push_back({Rect(350,120,250,80),"CALIBRAR","calibrar.bin"});

    botones.push_back({Rect(650,120,250,80),"SISTEMA","app.bin"});

    namedWindow("PROYECTO INTEGRADOR",WINDOW_AUTOSIZE);
    setMouseCallback("PROYECTO INTEGRADOR",mouseCallback);
    while(true)
    {
        menu.setTo(Scalar(35,35,35));

        putText(menu,"SISTEMA DE VISION ESTEREO", Point(180,60), FONT_HERSHEY_SIMPLEX, 1.2,Scalar(0,255,255), 3);

        for(auto &b : botones)
        {
            rectangle(menu,b.area,Scalar(0,180,255),FILLED);

            rectangle(menu,b.area,Scalar(255,255,255),2 );

            Size txtSize =
            getTextSize(
                b.texto,
                FONT_HERSHEY_SIMPLEX,
                0.8,
                2,
                0
            );

            int tx =
            b.area.x +
            (b.area.width - txtSize.width)/2;

            int ty =
            b.area.y +
            (b.area.height + txtSize.height)/2;

            putText(menu,b.texto,Point(tx,ty),FONT_HERSHEY_SIMPLEX,0.8,Scalar(0,0,0),2);
        }
        putText(menu,"ESC = Salir", Point(20,680),FONT_HERSHEY_SIMPLEX,0.7,Scalar(255,255,255),2);
        imshow("PROYECTO INTEGRADOR",menu);

        char key =
        (char)waitKey(30);

        if(key == 27)
            break;
    }

    destroyAllWindows();

    return 0;
}