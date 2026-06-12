#include <opencv2/opencv.hpp>
#include <iostream>
#include <vector>

using namespace cv;
using namespace std;

int main()
{
    Size boardSize(7, 7);      // 7x7 esquinas internas
    float squareSize = 2.5f;   // cm

    vector<Point3f> objectCorners; //puntos de tablero 3D

    for(int y = 0; y < boardSize.height; y++)
    {
        for(int x = 0; x < boardSize.width; x++)
        {
            objectCorners.push_back(
                Point3f(
                    x * squareSize,
                    y * squareSize,
                    0
                )
            );
        }
    }

    vector<vector<Point3f>> objectPoints;
    vector<vector<Point2f>> imagePointsL;
    vector<vector<Point2f>> imagePointsR;
//Leer imagenes de la carpeta fotos
    int totalImages = 30;

    for(int i = 0; i < totalImages; i++)
    {
        string leftName  = "fotos/imgL_" + to_string(i) + ".png";
        string rightName = "fotos/imgR_" + to_string(i) + ".png";

        Mat imgL = imread(leftName);
        Mat imgR = imread(rightName);

        if(imgL.empty() || imgR.empty())
            continue;

        Mat grayL, grayR;

        cvtColor(imgL,grayL,COLOR_BGR2GRAY);

        cvtColor(imgR,grayR,COLOR_BGR2GRAY);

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

        if(foundL && foundR)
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

            objectPoints.push_back(
                objectCorners
            );

            imagePointsL.push_back(
                cornersL
            );

            imagePointsR.push_back(
                cornersR
            );

            cout << "Par valido: "
                 << i << endl;
        }
    }

    if(objectPoints.size() < 10) //validacion
    {
        cout << "No existen suficientes pares validos."
             << endl;

        return -1;
    }

    cout << "Pares utilizados: "
         << objectPoints.size()
         << endl;

    Size imageSize(640,480);//matrices de calibracion

    Mat K1, D1;
    Mat K2, D2;

    Mat R, T, E, F;
    Mat R1, R2;
    Mat P1, P2;
    Mat Q;
//calibracion individual
    double rmsL =
    calibrateCamera(
        objectPoints,
        imagePointsL,
        imageSize,
        K1,
        D1,
        noArray(),
        noArray()
    );

    double rmsR =
    calibrateCamera(
        objectPoints,
        imagePointsR,
        imageSize,
        K2,
        D2,
        noArray(),
        noArray()
    );

    cout << "RMS Camara Izquierda: " << rmsL << endl;

    cout << "RMS Camara Derecha: " << rmsR << endl;

    double stereoError =
    stereoCalibrate(
        objectPoints,
        imagePointsL,
        imagePointsR,
        K1,
        D1,
        K2,
        D2,
        imageSize,
        R,
        T,
        E,
        F,
        CALIB_FIX_INTRINSIC,
        TermCriteria(
            TermCriteria::COUNT +
            TermCriteria::EPS,
            100,
            1e-5
        )
    );

    cout << "Error RMS Stereo: "<< stereoError<< endl;
//Rectificacion
    stereoRectify(
        K1,
        D1,
        K2,
        D2,
        imageSize,
        R,
        T,
        R1,
        R2,
        P1,
        P2,
        Q,
        CALIB_ZERO_DISPARITY,
        0
    );
//Generar mapa de rectificacion
    Mat mapLx, mapLy;
    Mat mapRx, mapRy;

    initUndistortRectifyMap(
        K1,
        D1,
        R1,
        P1,
        imageSize,
        CV_32FC1,
        mapLx,
        mapLy
    );

    initUndistortRectifyMap(
        K2,
        D2,
        R2,
        P2,
        imageSize,
        CV_32FC1,
        mapRx,
        mapRy
    );
//Guardar yaml
    FileStorage fs("calibracion_stereo.yml",FileStorage::WRITE);

    fs << "K1" << K1;
    fs << "D1" << D1;
    fs << "K2" << K2;
    fs << "D2" << D2;
    fs << "R"  << R;
    fs << "T"  << T;
    fs << "R1" << R1;
    fs << "R2" << R2;
    fs << "P1" << P1;
    fs << "P2" << P2;
    fs << "Q"  << Q;
    fs << "mapLx" << mapLx;
    fs << "mapLy" << mapLy;
    fs << "mapRx" << mapRx;
    fs << "mapRy" << mapRy;
    fs.release();
    cout << endl;//detalle
    cout << "======================================" << endl;
    cout << " CALIBRACION ESTEREO COMPLETADA "      << endl;
    cout << "======================================" << endl;
    cout << "Pares utilizados : "
         << objectPoints.size() << endl;
    cout << "Archivo generado : calibracion_stereo.yml"
         << endl;
    cout << "======================================"
         << endl;
    return 0;
}