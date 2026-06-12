#include <opencv2/opencv.hpp>
#include <iostream>
#include <thread>
#include <mutex>

using namespace cv;
using namespace std;
mutex mtxL;
mutex mtxR;

void capture(VideoCapture& cap,Mat& frame, bool& ok,mutex& mtx)
{
    lock_guard<mutex> lock(mtx);
    ok = cap.read(frame);
}

int main()
{
    string urlL =
    "http://192.168.1.6:81/stream";

    string urlR =
    "http://192.168.1.8:81/stream";

    VideoCapture capL(urlL,CAP_FFMPEG);

    VideoCapture capR(urlR,CAP_FFMPEG);

    capL.set(CAP_PROP_BUFFERSIZE,1);

    capR.set(CAP_PROP_BUFFERSIZE,1);

    if(!capL.isOpened() || !capR.isOpened() )
    {
        cout
        << "Error al abrir las camaras"
        << endl;

        return -1;
    }
//Configuracion de tablero
    Size boardSize(7,7);

    int contador = 0;

    Mat frameL;
    Mat frameR;

    namedWindow("CAPTURA ESTEREO",WINDOW_NORMAL);

    resizeWindow("CAPTURA ESTEREO",1280, 480);

    while(true)
    {
        bool okL = false;
        bool okR = false;

        thread hiloL(
            capture,
            ref(capL),
            ref(frameL),
            ref(okL),
            ref(mtxL)
        );

        thread hiloR(
            capture,
            ref(capR),
            ref(frameR),
            ref(okR),
            ref(mtxR)
        );

        hiloL.join();
        hiloR.join();

        if(!okL || !okR)
        {
            cout
            << "Frame perdido"
            << endl;

            continue;
        }

        if(
            frameL.empty() ||
            frameR.empty()
        )
        {
            continue;
        }
//ajustar tamaño

        resize(frameL,frameL,Size(640,480));

        resize(frameR,frameR,Size(640,480));
//detectar tablero
        Mat grayL;
        Mat grayR;

        cvtColor(frameL,grayL,COLOR_BGR2GRAY);

        cvtColor(frameR,grayR,COLOR_BGR2GRAY);

        vector<Point2f> cornersL;
        vector<Point2f> cornersR;

        bool foundL =
        findChessboardCorners(
            grayL,
            boardSize,
            cornersL,
            CALIB_CB_ADAPTIVE_THRESH |
            CALIB_CB_NORMALIZE_IMAGE
        );

        bool foundR =
        findChessboardCorners(
            grayR,
            boardSize,
            cornersR,
            CALIB_CB_ADAPTIVE_THRESH |
            CALIB_CB_NORMALIZE_IMAGE
        );

        if(foundL)
        {
            cornerSubPix(
                grayL,
                cornersL,
                Size(11,11),
                Size(-1,-1),
                TermCriteria(
                    TermCriteria::EPS +
                    TermCriteria::COUNT,
                    30,
                    0.01
                )
            );
        }

        if(foundR)
        {
            cornerSubPix(
                grayR,
                cornersR,
                Size(11,11),
                Size(-1,-1),
                TermCriteria(
                    TermCriteria::EPS +
                    TermCriteria::COUNT,
                    30,
                    0.01
                )
            );
        }

        drawChessboardCorners(
            frameL,
            boardSize,
            cornersL,
            foundL
        );

        drawChessboardCorners(
            frameR,
            boardSize,
            cornersR,
            foundR
        );
//unir imagen
        Mat canvas;

        hconcat(
            frameL,
            frameR,
            canvas
        );
//informacion en la pantalla

        putText(
            canvas,
            "CAPTURA PARA CALIBRACION ESTEREO",
            Point(20,30),
            FONT_HERSHEY_SIMPLEX,
            0.8,
            Scalar(0,255,255),
            2
        );

        putText(
            canvas,
            "S : Guardar imagen",
            Point(20,65),
            FONT_HERSHEY_SIMPLEX,
            0.7,
            Scalar(255,255,255),
            2
        );

        putText(
            canvas,
            "ESC : Salir",
            Point(20,95),
            FONT_HERSHEY_SIMPLEX,
            0.7,
            Scalar(255,255,255),
            2
        );

        putText(
            canvas,
            "Pares guardados: " +
            to_string(contador),
            Point(20,125),
            FONT_HERSHEY_SIMPLEX,
            0.7,
            Scalar(0,255,0),
            2
        );

        string estado =
        (foundL && foundR)
        ? "TABLERO DETECTADO"
        : "BUSCANDO TABLERO";

        Scalar colorEstado =
        (foundL && foundR)
        ? Scalar(0,255,0)
        : Scalar(0,0,255);

        putText(
            canvas,
            estado,
            Point(900,40),
            FONT_HERSHEY_SIMPLEX,
            0.8,
            colorEstado,
            2
        );

        imshow( "CAPTURA ESTEREO",canvas);
        char key =
        (char)waitKey(1);

        if((key == 's' || key == 'S') && foundL && foundR)
        {
            string nombreL = "fotos/imgL_" + to_string(contador) + ".png";

            string nombreR = "fotos/imgR_" + to_string(contador) + ".png";

            imwrite(nombreL,frameL);

            imwrite(nombreR,frameR);

            cout << "Par " << contador << " guardado." << endl;
            contador++;
        }

        if(key == 27)
        {
            break;
        }
    }
    capL.release();
    capR.release();

    destroyAllWindows();

    return 0;
}