/*
 * Copyright (c) 2021-2022 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "camera_utils.h"
#include <cstdio>
#include <fcntl.h>
#include <securec.h>
#include <sys/time.h>
#include <unistd.h>
#include "camera_util.h"
#include "camera_log.h"

namespace OHOS {
namespace CameraStandard {
camera_format_t CameraUtils::GetCameraMetadataFormat(CameraFormat format)
{
    camera_format_t metaFormat = OHOS_CAMERA_FORMAT_YCRCB_420_SP;
    const std::unordered_map<CameraFormat, camera_format_t> mapToMetadataFormat = {
        {CAMERA_FORMAT_YUV_420_SP, OHOS_CAMERA_FORMAT_YCRCB_420_SP},
        {CAMERA_FORMAT_JPEG, OHOS_CAMERA_FORMAT_JPEG},
        {CAMERA_FORMAT_RGBA_8888, OHOS_CAMERA_FORMAT_RGBA_8888},
        {CAMERA_FORMAT_YCBCR_420_888, OHOS_CAMERA_FORMAT_YCBCR_420_888}
    };
    auto itr = mapToMetadataFormat.find(format);
    if (itr != mapToMetadataFormat.end()) {
        metaFormat = itr->second;
    }
    return metaFormat;
}
uint64_t CameraUtils::GetCurrentLocalTimeStamp()
{
    std::chrono::time_point<std::chrono::system_clock, std::chrono::milliseconds> tp =
        std::chrono::time_point_cast<std::chrono::milliseconds>(std::chrono::system_clock::now());
    auto tmp = std::chrono::duration_cast<std::chrono::milliseconds>(tp.time_since_epoch());
    return tmp.count();
}

int32_t CameraUtils::SaveYUV(const char* buffer, int32_t size, SurfaceType type)
{
    char path[PATH_MAX] = {0};
    int32_t retVal;

    if ((buffer == nullptr) || (size == 0)) {
        printf("buffer is null or size is 0\n");
        return -1;
    }

    printf("CameraUtils::SaveYUV(), type: %d\n", type);
    if (type == SurfaceType::PREVIEW) {
        (void)system("mkdir -p /data/media/preview");
        retVal = sprintf_s(path, sizeof(path) / sizeof(path[0]), "/data/media/preview/%s_%lld.yuv", "preview",
                           GetCurrentLocalTimeStamp());
        if (retVal < 0) {
            printf("Path Assignment failed\n");
            return -1;
        }
    } else if (type == SurfaceType::PHOTO) {
        (void)system("mkdir -p /data/media/photo");
        retVal = sprintf_s(path, sizeof(path) / sizeof(path[0]), "/data/media/photo/%s_%lld.jpg", "photo",
                           GetCurrentLocalTimeStamp());
        if (retVal < 0) {
            printf("Path Assignment failed\n");
            return -1;
        }
    } else if (type == SurfaceType::SECOND_PREVIEW) {
        (void)system("mkdir -p /data/media/preview2");
        retVal = sprintf_s(path, sizeof(path) / sizeof(path[0]), "/data/media/preview2/%s_%lld.yuv", "preview2",
                           GetCurrentLocalTimeStamp());
        if (retVal < 0) {
            printf("Path Assignment failed\n");
            return -1;
        }
    } else {
        printf("Unexpected flow!\n");
        return -1;
    }

    printf("%s, saving file to %s\n", __FUNCTION__, path);
    int imgFd = open(path, O_RDWR | O_CREAT, FILE_PERMISSIONS_FLAG);
    if (imgFd == -1) {
        printf("%s, open file failed, errno = %s.\n", __FUNCTION__, strerror(errno));
        return -1;
    }
    int ret = write(imgFd, buffer, size);
    if (ret == -1) {
        printf("%s, write file failed, error = %s\n", __FUNCTION__, strerror(errno));
        close(imgFd);
        return -1;
    }
    close(imgFd);
    return 0;
}

bool CameraUtils::IsNumber(const char number[])
{
    for (int i = 0; number[i] != 0; i++) {
        if (!std::isdigit(number[i])) {
            return false;
        }
    }
    return true;
}

int32_t CameraUtils::SaveVideoFile(const char* buffer, int32_t size, VideoSaveMode operationMode, int32_t &fd)
{
    int32_t retVal = 0;

    if (operationMode == VideoSaveMode::CREATE) {
        char path[255] = {0};

        (void)system("mkdir -p /data/media/video");
        retVal = sprintf_s(path, sizeof(path) / sizeof(path[0]),
                           "/data/media/video/%s_%lld.h264", "video", GetCurrentLocalTimeStamp());
        if (retVal < 0) {
            printf("Failed to create video file name\n");
            return -1;
        }
        printf("%s, save video to file %s\n", __FUNCTION__, path);
        fd = open(path, O_RDWR | O_CREAT, FILE_PERMISSIONS_FLAG);
        if (fd == -1) {
            std::cout << "open file failed, errno = " << strerror(errno) << std::endl;
            return -1;
        }
    } else if (operationMode == VideoSaveMode::APPEND && fd != -1) {
        int32_t ret = write(fd, buffer, size);
        if (ret == -1) {
            std::cout << "write file failed, error = " << strerror(errno) << std::endl;
            close(fd);
            fd = -1;
            return fd;
        }
    } else { // VideoSaveMode::CLOSE
        if (fd != -1) {
            close(fd);
            fd = -1;
        }
    }
    return 0;
}

TestCameraMngerCallback::TestCameraMngerCallback(const char* testName) : testName_(testName) {
}

void TestCameraMngerCallback::OnCameraStatusChanged(const CameraStatusInfo &cameraStatusInfo) const
{
    printf("OnCameraStatusChanged()\n");
    return;
}

void TestCameraMngerCallback::OnFlashlightStatusChanged(const std::string &cameraID,
                                                        const FlashStatus flashStatus) const
{
    printf("OnFlashlightStatusChanged(), testName_: %s, cameraID: %s, flashStatus: %d\n",
                    testName_, cameraID.c_str(), flashStatus);
    return;
}

TestDeviceCallback::TestDeviceCallback(const char* testName) : testName_(testName) {
}

void TestDeviceCallback::OnError(const int32_t errorType, const int32_t errorMsg) const
{
    printf("TestDeviceCallback::OnError(), testName_: %s, errorType: %d, errorMsg: %d\n",
                    testName_, errorType, errorMsg);
    return;
}

TestOnResultCallback::TestOnResultCallback(const char* testName) : testName_(testName) {
}

void TestOnResultCallback::OnResult(const uint64_t timestamp,
                                    const std::shared_ptr<Camera::CameraMetadata> &result) const
{
    printf("TestOnResultCallback::OnResult(), testName_: %s\n",
                    testName_);
    return;
}


TestPhotoOutputCallback::TestPhotoOutputCallback(const char* testName) : testName_(testName) {
}

void TestPhotoOutputCallback::OnCaptureStarted(const int32_t captureID) const
{
    printf("PhotoOutputCallback:OnCaptureStarted(), testName_: %s, captureID: %d\n",
                   testName_, captureID);
}

void TestPhotoOutputCallback::OnCaptureEnded(const int32_t captureID, const int32_t frameCount) const
{
    printf("TestPhotoOutputCallback:OnCaptureEnded(), testName_: %s, captureID: %d,"
                   " frameCount: %d\n", testName_, captureID, frameCount);
}

void TestPhotoOutputCallback::OnFrameShutter(const int32_t captureId, const uint64_t timestamp) const
{
    printf("OnFrameShutter(), testName_: %s, captureID: %d\n", testName_, captureId);
}

void TestPhotoOutputCallback::OnCaptureError(const int32_t captureId, const int32_t errorCode) const
{
    printf("OnCaptureError(), testName_: %s, captureID: %d, errorCode: %d\n",
                   testName_, captureId, errorCode);
}

TestPreviewOutputCallback::TestPreviewOutputCallback(const char* testName) : testName_(testName) {
}

void TestPreviewOutputCallback::OnFrameStarted() const
{
    printf("TestPreviewOutputCallback:OnFrameStarted(), testName_: %s\n", testName_);
}
void TestPreviewOutputCallback::OnFrameEnded(const int32_t frameCount) const
{
    printf("TestPreviewOutputCallback:OnFrameEnded(), testName_: %s, frameCount: %d\n",
                   testName_, frameCount);
}
void TestPreviewOutputCallback::OnError(const int32_t errorCode) const
{
    printf("TestPreviewOutputCallback:OnError(), testName_: %s, errorCode: %d\n",
                   testName_, errorCode);
}

TestVideoOutputCallback::TestVideoOutputCallback(const char* testName) : testName_(testName) {
}

void TestVideoOutputCallback::OnFrameStarted() const
{
    printf("TestVideoOutputCallback:OnFrameStarted(), testName_: %s\n", testName_);
}

void TestVideoOutputCallback::OnFrameEnded(const int32_t frameCount) const
{
    printf("TestVideoOutputCallback:OnFrameEnded(), testName_: %s, frameCount: %d\n",
                   testName_, frameCount);
}

void TestVideoOutputCallback::OnError(const int32_t errorCode) const
{
    printf("TestVideoOutputCallback:OnError(), testName_: %s, errorCode: %d\n",
                   testName_, errorCode);
}

SurfaceListener::SurfaceListener(const char* testName, SurfaceType type, int32_t &fd, sptr<IConsumerSurface> surface)
    : testName_(testName), surfaceType_(type), fd_(fd), surface_(surface) {
}

void SurfaceListener::OnBufferAvailable()
{
    int32_t flushFence = 0;
    int64_t timestamp = 0;
    OHOS::Rect damage;
    static SurfaceType lastSurfaceType_ = SurfaceType::PREVIEW;

    if (lastSurfaceType_ != surfaceType_) {
        lastSurfaceType_ = surfaceType_;
        printf("SurfaceListener::OnBufferAvailable(), testName_: %s, surfaceType_: %d\n",
                    testName_, surfaceType_);
    }

    OHOS::sptr<OHOS::SurfaceBuffer> buffer = nullptr;
    if (surface_ == nullptr) {
        printf("OnBufferAvailable:surface_ is null\n");
        return;
    }
    surface_->AcquireBuffer(buffer, flushFence, timestamp, damage);
    if (buffer != nullptr) {
        char* addr = static_cast<char *>(buffer->GetVirAddr());
        int32_t size = buffer->GetSize();

        switch (surfaceType_) {
            case SurfaceType::PREVIEW:
                if (previewIndex_ % CameraUtils::PREVIEW_SKIP_FRAMES == 0
                    && CameraUtils::SaveYUV(addr, size, surfaceType_) != CAMERA_OK) {
                    printf("Failed to save buffer\n");
                    previewIndex_ = 0;
                }
                previewIndex_++;
                break;

            case SurfaceType::SECOND_PREVIEW:
                if (secondPreviewIndex_ % CameraUtils::PREVIEW_SKIP_FRAMES == 0
                    && CameraUtils::SaveYUV(addr, size, surfaceType_) != CAMERA_OK) {
                    printf("Failed to save buffer\n");
                    secondPreviewIndex_ = 0;
                }
                secondPreviewIndex_++;
                break;

            case SurfaceType::PHOTO:
                if (CameraUtils::SaveYUV(addr, size, surfaceType_) != CAMERA_OK) {
                    printf("Failed to save buffer\n");
                }
                break;

            case SurfaceType::VIDEO:
                if (fd_ == -1 && (CameraUtils::SaveVideoFile(nullptr, 0, VideoSaveMode::CREATE, fd_) != CAMERA_OK)) {
                    printf("Failed to Create video file\n");
                }
                if (CameraUtils::SaveVideoFile(addr, size, VideoSaveMode::APPEND, fd_) != CAMERA_OK) {
                    printf("Failed to save buffer\n");
                }
                break;

            default:
                printf("Unexpected type\n");
                break;
        }
        surface_->ReleaseBuffer(buffer, -1);
    } else {
        printf("AcquireBuffer failed!\n");
    }
}
} // namespace CameraStandard
} // namespace OHOS

