#include <opencv2/opencv.hpp>
#include <opencv2/ximgproc.hpp>
#include <iostream>
#include <thread>
#include <mutex>
#include <deque>
#include <cmath>

using namespace cv;
using namespace std;

// MUTEX PARA CAPTURA CONCURRENTE
mutex mtxL;
mutex mtxR;

// CAPTURA DE FRAMES (Optimizado con clonación local segura)
void captureFrame(VideoCapture &cap, Mat &frame, bool &ok, mutex &mtx)
{
    Mat temp;
    bool success = cap.read(temp);
    lock_guard<mutex> lock(mtx);
    if (success && !temp.empty()) {
        frame = temp.clone();
        ok = true;
    } else {
        ok = false;
    }
}

// EFECTO DE FUEGO (REALIDAD AUMENTADA)
void drawFire(Mat &img, Point center, int scale)
{
    ellipse(img, center, Size(scale, scale * 2), 0, 0, 360, Scalar(0, 0, 255), -1);
    ellipse(img, Point(center.x, center.y - scale / 2), 
            Size(scale / 2, scale), 0, 0, 360, Scalar(0, 165, 255), -1);
    ellipse(img, Point(center.x, center.y - scale), 
            Size(scale / 4, scale / 2), 0, 0, 360, Scalar(0, 255, 255), -1);
}

int main()
{
    // APERTURA DE ESP32-CAM
    string urlL = "http://192.168.1.6:81/stream";
    string urlR = "http://192.168.1.8:81/stream";

    VideoCapture capL(urlL, CAP_FFMPEG);
    VideoCapture capR(urlR, CAP_FFMPEG);

    // Evitar acumulación de retraso en el buffer de red
    capL.set(CAP_PROP_BUFFERSIZE, 1);
    capR.set(CAP_PROP_BUFFERSIZE, 1);

    if (!capL.isOpened() || !capR.isOpened())
    {
        cout << "Error al abrir las camaras." << endl;
        return -1;
    }

    // CARGAR CALIBRACIÓN
    FileStorage fs("calibracion_stereo.yml", FileStorage::READ);
    if (!fs.isOpened())
    {
        cout << "No se pudo abrir calibracion_stereo.yml" << endl;
        return -1;
    }

    Mat mapLx, mapLy;
    Mat mapRx, mapRy;
    Mat Q;

    fs["mapLx"] >> mapLx;
    fs["mapLy"] >> mapLy;
    fs["mapRx"] >> mapRx;
    fs["mapRy"] >> mapRy;
    fs["Q"] >> Q;
    fs.release();

    // CLAHE
    Ptr<CLAHE> clahe = createCLAHE();
    clahe->setClipLimit(4.0);
    clahe->setTilesGridSize(Size(8, 8));

    // STEREO SGBM
    int numDisp = 96;
    int blockSize = 7;
    int uniqueness = 5;

    Ptr<StereoSGBM> stereo = StereoSGBM::create(0, numDisp, blockSize);
    stereo->setP1(8 * blockSize * blockSize);
    stereo->setP2(32 * blockSize * blockSize);
    stereo->setMode(StereoSGBM::MODE_SGBM);
    stereo->setSpeckleWindowSize(50);
    stereo->setSpeckleRange(16);
    stereo->setDisp12MaxDiff(1);
    stereo->setPreFilterCap(63);

    Ptr<StereoMatcher> rightMatcher = ximgproc::createRightMatcher(stereo);
    Ptr<ximgproc::DisparityWLSFilter> wls = ximgproc::createDisparityWLSFilter(stereo);

    wls->setLambda(8000);
    wls->setSigmaColor(1.5);

    // INTERFAZ
    namedWindow("STEREO APP", WINDOW_NORMAL);
    resizeWindow("STEREO APP", 1280, 960);

    createTrackbar("NumDisp", "STEREO APP", &numDisp, 256);
    createTrackbar("BlockSize", "STEREO APP", &blockSize, 21);
    createTrackbar("Unique", "STEREO APP", &uniqueness, 50);

    Mat frameL, frameR;
    Mat rectL, rectR;
    Mat grayL, grayR;
    Mat disparity, disparityRight, disparityWLS, disparityFloat, disparity8;
    Mat xyz;

    deque<float> history;
    const int MAX_HISTORY = 10;
    double fps = 0;
    float distancia = 0; // Persistencia de la distancia si falla el cálculo temporal
    int64 t0 = getTickCount();

    // BUCLE PRINCIPAL
    while (true)
    {
        bool okL = false;
        bool okR = false;

        // Lanzamiento de hilos para captura simultánea
        thread hiloL(captureFrame, ref(capL), ref(frameL), ref(okL), ref(mtxL));
        thread hiloR(captureFrame, ref(capR), ref(frameR), ref(okR), ref(mtxR));
        hiloL.join();
        hiloR.join();

        // Control de teclado preventivo incluso si falla la captura de red
        char key = (char)waitKey(1);
        if (key == 27) break;

        if (!okL || !okR || frameL.empty() || frameR.empty())
            continue;

        resize(frameL, frameL, Size(640, 480));
        resize(frameR, frameR, Size(640, 480));

        remap(frameL, rectL, mapLx, mapLy, INTER_LINEAR);
        remap(frameR, rectR, mapRx, mapRy, INTER_LINEAR);

        Mat rectColor = rectL.clone();
        cvtColor(rectL, grayL, COLOR_BGR2GRAY);
        cvtColor(rectR, grayR, COLOR_BGR2GRAY);

        clahe->apply(grayL, grayL);
        clahe->apply(grayR, grayR);

        GaussianBlur(grayL, grayL, Size(5, 5), 0);
        GaussianBlur(grayR, grayR, Size(5, 5), 0);

        // Validación de parámetros del Trackbar
        if (blockSize < 5) blockSize = 5;
        if (blockSize % 2 == 0) blockSize++;
        if (numDisp < 16) numDisp = 16;
        numDisp = (numDisp / 16) * 16;

        stereo->setNumDisparities(numDisp);
        stereo->setBlockSize(blockSize);
        stereo->setUniquenessRatio(uniqueness);
        
        stereo->compute(grayL, grayR, disparity);
        rightMatcher->compute(grayR, grayL, disparityRight);

        wls->filter(disparity, rectColor, disparityWLS, disparityRight);
        disparityWLS.convertTo(disparityFloat, CV_32F, 1.0 / 16.0);
        reprojectImageTo3D(disparityFloat, xyz, Q, true);
        normalize(disparityWLS, disparity8, 0, 255, NORM_MINMAX, CV_8U);

        int cx = 320;
        int cy = 240;

        circle(rectColor, Point(cx, cy), 5, Scalar(0, 0, 255), -1);
        Point3f point(0, 0, 0);
        int count = 0;
        
        for (int y = cy - 2; y <= cy + 2; y++)
        {
            for (int x = cx - 2; x <= cx + 2; x++)
            {
                Point3f p = xyz.at<Point3f>(y, x);
                if (isfinite(p.z) && p.z > 0 && p.z < 500)
                {
                    point += p;
                    count++;
                }
            }
        }

        // Si hay datos válidos recalculamos la distancia, si no, conserva la última válida
        if (count > 0)
        {
            point.x /= count;
            point.y /= count;
            point.z /= count;

            // Aplicamos tu factor de corrección empírico (Dividido para 4.0)
            // para ajustar la lectura a los 60 cm reales.
            float distanciaRaw = fabs(point.z) / 6.0f; 
            
            history.push_back(distanciaRaw);
            if (history.size() > MAX_HISTORY)
            {
                history.pop_front();
            }

            float suma = 0;
            for (float d : history) suma += d;
            distancia = suma / history.size();
        }

        // Determinar tamaño del efecto de fuego adaptado a la nueva escala real (en cm)
        int fireSize = 40;
        if (distancia < 30)          fireSize = 100; // Muy cerca (menos de 30 cm)
        else if (distancia < 70)     fireSize = 70;  // Distancia media (alrededor de tus 60 cm)
        else                         fireSize = 40;  // Lejos (más de 70 cm)

        // Solo dibuja el fuego si la distancia calculada es coherente y real
        if (distancia > 0) {
            drawFire(rectColor, Point(cx, cy), fireSize);
        }

        // CONSTRUCCIÓN DEL CANVAS INTERFAZ
        Mat canvas(960, 1280, CV_8UC3, Scalar(0, 0, 0));

        rectColor.copyTo(canvas(Rect(0, 0, 640, 480)));
        rectR.copyTo(canvas(Rect(640, 0, 640, 480)));

        // SOLUCIÓN AL CRASH DE CANALES: Convertir la disparidad a BGR antes de copiarla
        Mat depthView, depthViewBGR;
        resize(disparity8, depthView, Size(640, 480));
        cvtColor(depthView, depthViewBGR, COLOR_GRAY2BGR); 
        depthViewBGR.copyTo(canvas(Rect(320, 480, 640, 480)));

        // Textos superpuestos
        putText(canvas, "Camara Izquierda", Point(20, 25), FONT_HERSHEY_SIMPLEX, 0.7, Scalar(255, 255, 255), 2);
        putText(canvas, "Camara Derecha", Point(680, 25), FONT_HERSHEY_SIMPLEX, 0.7, Scalar(255, 255, 255), 2);
        putText(canvas, "Mapa de Disparidad", Point(470, 510), FONT_HERSHEY_SIMPLEX, 0.8, Scalar(255, 255, 255), 2);
        
        string distText = (distancia == 0) ? "Distancia: Calculando..." : "Distancia: " + to_string((int)distancia) + " cm";
        putText(canvas, distText, Point(430, 560), FONT_HERSHEY_SIMPLEX, 0.9, Scalar(0, 255, 255), 2);

        // Cálculo de Rendimiento (FPS)
        int64 t1 = getTickCount();
        fps = getTickFrequency() / (t1 - t0);
        t0 = t1;
        putText(canvas, "FPS: " + to_string((int)fps), Point(20, 520), FONT_HERSHEY_SIMPLEX, 0.8, Scalar(0, 255, 0), 2);
        
        imshow("STEREO APP", canvas);
    }

    // LIBERAR RECURSOS
    capL.release();
    capR.release();
    destroyAllWindows();
    return 0;
}