#include <opencv2/opencv.hpp>
#include <iostream>
#include <string>
#include <filesystem>

cv::Mat readImgProcess(char* filePath){
    cv::Mat img = cv::imread(filePath, cv::IMREAD_UNCHANGED);
    if (img.empty()) {
        std::cerr << "画像が読み込めません: " << filePath << std::endl;
        std::exit(EXIT_FAILURE);
    }
    if (img.channels() == 3) {
        cv::cvtColor(img, img, cv::COLOR_BGR2BGRA);
    }
    return img;
}

cv::Mat rotateProcess(const cv::Mat img, int angle ){
    cv::Mat dst;
    if (angle == 90) {
        cv::rotate(img, dst, cv::ROTATE_90_CLOCKWISE);
    } 
    else if (angle == 270) {
        cv::rotate(img, dst, cv::ROTATE_90_COUNTERCLOCKWISE);
    }
    return dst;
}

// 透過合成関数（BGRA同士の合成に対応）
void overlayImage(cv::Mat& background, const cv::Mat& foreground, const cv::Point2i& location) {
    // 背景も前景も4チャンネルであることを前提とする
    CV_Assert(background.channels() == 4 && foreground.channels() == 4);

    for (int y = 0; y < foreground.rows; ++y) {
        int bgY = location.y + y;
        if (bgY >= background.rows || bgY < 0) break;

        for (int x = 0; x < foreground.cols; ++x) {
            int bgX = location.x + x;
            if (bgX >= background.cols || bgX < 0) break;
    
            // 前景ピクセル (BGRA)
            cv::Vec4b fPixel = foreground.at<cv::Vec4b>(y, x);
            float fAlpha = fPixel[3] / 255.0f; // 前景の透明度 (0.0~1.0)

            if (fAlpha > 0) {
                // 背景ピクセル (BGRA)
                cv::Vec4b bPixel = background.at<cv::Vec4b>(bgY, bgX);
                float bAlpha = bPixel[3] / 255.0f; // 背景の透明度

                // アルファブレンディングの公式 (背景も透明な場合)
                float outAlpha = fAlpha + bAlpha * (1.0f - fAlpha);
                
                if (outAlpha > 0) {
                    cv::Vec4b outPixel;
                    // BGR成分の合成
                    for (int c = 0; c < 3; ++c) {
                        outPixel[c] = (uchar)((fPixel[c] * fAlpha + bPixel[c] * bAlpha * (1.0f - fAlpha)) / outAlpha);
                    }
                    // アルファ成分の合成
                    outPixel[3] = (uchar)(outAlpha * 255.0f);
                    
                    background.at<cv::Vec4b>(bgY, bgX) = outPixel;
                }
            }
        }
    }
}

void pasteProcess(cv::Rect& src,cv::Mat& dstCanvas,cv::Mat originalImg, int angle, int y, int x){
    cv::Mat rotated = rotateProcess(originalImg(src), angle);
    cv::Point2i pos(x * rotated.cols, y * rotated.rows);
    overlayImage(dstCanvas, rotated, pos);
}

void saveImg(cv::Mat canvas, std::string saveFolderName, std::string baseName, int angle){
    std::string direction = "";
    switch (angle)
    {
    case 90:
        direction = "Right";
        break;
    case 270:
        direction = "Left";
        break;
    }
    std::string out = saveFolderName + "/" + baseName + "_fallDown" + direction +".png";
    cv::imwrite(out, canvas);
}

int main(int argc, char** argv) {
    namespace fs = std::filesystem;
    if (argc < 3){
        std::cout << "Usage: ./fallDown <image_path> <save_path>" << std::endl;
        return -1;
    }
    char* fileName = argv[1];
    char* saveName = argv[2];
    cv::Mat originalImg = readImgProcess(fileName);

    int rows = 4;
    int cols = 6;
    int partW = originalImg.cols / cols;
    int partH = originalImg.rows / rows;

    int canvasW = partH * cols;
    int canvasH = partW * rows;

    cv::Mat canvas90 = cv::Mat(canvasH, canvasW, CV_8UC4, cv::Scalar(0, 0, 0, 0));
    cv::Mat canvas270 = cv::Mat(canvasH, canvasW, CV_8UC4, cv::Scalar(0, 0, 0, 0));

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            cv::Rect roi(j * partW, i * partH, partW, partH);

            pasteProcess(roi, canvas90, originalImg, 90, i, j);
            pasteProcess(roi, canvas270, originalImg, 270, i, j);
        }
    }

    if (!fs::exists(saveName)) {
        fs::create_directory(saveName);
    } 
    
    fs::path p(fileName); 
    std::string baseName = p.stem().string(); 

    fs::path s(saveName); 
    std::string saveFolderName = s.stem().string(); 

    saveImg(canvas90, saveFolderName, baseName, 90);

    saveImg(canvas270, saveFolderName, baseName, 270);
}