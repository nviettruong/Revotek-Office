# Revotek Office

Mã nguồn của **Revotek Office 10.0.0.176**, bộ phần mềm văn phòng cho Windows (văn bản, bảng tính, trình chiếu, PDF).

Revotek Office là **bản đã sửa đổi** của ONLYOFFICE Desktop Editors 10.0.0.176, phần mềm gốc do Ascensio System SIA phát triển. Công ty TNHH Giải pháp và Dịch vụ Revotek sửa đổi từ ngày 27/12/2026. Đây không phải sản phẩm chính thức của ONLYOFFICE và không được Ascensio System SIA bảo trợ.

*This repository holds the source code of Revotek Office 10.0.0.176, a modified version (since 2026-12-27) of ONLYOFFICE Desktop Editors by Ascensio System SIA. It is not an official ONLYOFFICE product.*

## Nội dung / Contents

| Thư mục | Bản gốc | Revotek đã sửa |
|---|---|---|
| `desktop-apps` | [ONLYOFFICE/desktop-apps](https://github.com/ONLYOFFICE/desktop-apps) `v10.0.0.176` | Thương hiệu, thanh chọn ngôn ngữ, dùng thử và kích hoạt, bộ cài 6 ngôn ngữ |
| `web-apps` | [ONLYOFFICE/web-apps](https://github.com/ONLYOFFICE/web-apps) `v10.0.0.176` | Bản dịch menu Việt, Trung (giản thể, phồn thể), Hàn, Nhật |
| `sdkjs` | [ONLYOFFICE/sdkjs](https://github.com/ONLYOFFICE/sdkjs) `v10.0.0.176` | Một phương thức cho plugin: mở hộp lưu PDF; đổi phông trong 8 mẫu slide sang Be Vietnam Pro |
| `build-windows` | | Script build, bản vá cho `build_tools` và V8, phông Be Vietnam Pro (giấy phép OFL) |
| `thuong-hieu` | | Logo Revotek |

### Các phần giữ nguyên bản gốc / Unmodified components

| Kho | Commit |
|---|---|
| [build_tools](https://github.com/ONLYOFFICE/build_tools) | [`8cccb38318`](https://github.com/ONLYOFFICE/build_tools/tree/8cccb383182f45f5171a7c6d62f49ebf37aab400) |
| [core](https://github.com/ONLYOFFICE/core) | [`76af764fcb`](https://github.com/ONLYOFFICE/core/tree/76af764fcb777291098c73728044249b6893af6a) |
| [core-fonts](https://github.com/ONLYOFFICE/core-fonts) | [`7030c6681f`](https://github.com/ONLYOFFICE/core-fonts/tree/7030c6681fb5bbed560675cb42422f91df15d5c9) |
| [desktop-sdk](https://github.com/ONLYOFFICE/desktop-sdk) | [`a75c35326a`](https://github.com/ONLYOFFICE/desktop-sdk/tree/a75c35326aad475a5a4ec904baa9a5d518bcc162) |
| [dictionaries](https://github.com/ONLYOFFICE/dictionaries) | [`d3223bbb77`](https://github.com/ONLYOFFICE/dictionaries/tree/d3223bbb777883db66ac3cd249f71c6ebdc992c7) |
| [document-templates](https://github.com/ONLYOFFICE/document-templates) | [`0a52fb76fa`](https://github.com/ONLYOFFICE/document-templates/tree/0a52fb76fa53fddf7d70da28878537cde3d29421) |
| [sdkjs-forms](https://github.com/ONLYOFFICE/sdkjs-forms) | [`0148c8ed3f`](https://github.com/ONLYOFFICE/sdkjs-forms/tree/0148c8ed3f799136431be49d4d83b4064fbafd01) |
| [onlyoffice.github.io](https://github.com/ONLYOFFICE/onlyoffice.github.io) | [`931d3889dc`](https://github.com/ONLYOFFICE/onlyoffice.github.io/tree/931d3889dc90c910e122de8b553f3f433af5b1be) |
| [oforms.onlyoffice.com](https://github.com/ONLYOFFICE/oforms.onlyoffice.com) | [`4f1c4882b1`](https://github.com/ONLYOFFICE/oforms.onlyoffice.com/tree/4f1c4882b1ac83cec37ba7a8e7e9834e77fe1f68) |

`build_tools` dùng kèm bản vá `build-windows/build_tools.patch`.

## Build trên Windows (64-bit)

Cần Visual Studio 2019 (C++), Qt 5.15.2 (msvc2019_64), Python 3.12, Node.js, CMake, Strawberry Perl, Git, Inno Setup 6. Các script dùng thư mục cố định `C:\oo`.

1. Chép `desktop-apps`, `web-apps`, `sdkjs` của kho này và các script trong `build-windows` vào `C:\oo` (`phong.py` cần thư mục `phong-chu` nằm cạnh). Clone các kho trong bảng trên vào `C:\oo`, đúng commit, với `core.autocrlf=false`.
2. Trong `C:\oo\build_tools`: áp `build_tools.patch`, rồi chạy
   `python configure.py --update 0 --branch tags/v10.0.0.176 --clean 0 --module desktop --platform win_64 --qt-dir "C:\Qt\5.15.2" --vs-version 2019 --config no_tests`
3. Trong `C:\oo`: `python third.py rest`, rồi `python third.py v8`. Nếu V8 dừng vì thiếu bộ gỡ lỗi Windows, áp `v8-vs_toolchain.patch` trong thư mục `build` của V8 rồi chạy lại.
4. `python phong.py` (chép phông Be Vietnam Pro vào `core-fonts`), `python js.py`, `python native.py 0 43`, `python deploy.py`.
5. Tạo bộ cài: đặt `Vietnamese.isl` và `ChineseSimplified.isl` (kho [jrsoftware/issrc](https://github.com/jrsoftware/issrc)) vào `C:\oo\bo-cai\ngon-ngu`, rồi `python bo_cai.py`.

Địa chỉ máy chủ key và khóa công khai được đặt khi build bằng biến `RVK_KEY_SERVER`, `RVK_KEY_PUBLIC` (xem `desktop-apps/win-linux/src/license/license_config.h`).

## Giấy phép / License

GNU AGPL v3 kèm các điều khoản bổ sung của Ascensio System SIA, xem [LICENSE](LICENSE). Thành phần bên thứ ba giữ giấy phép riêng, ghi trong từng thư mục. Phần mềm được cung cấp nguyên trạng, không kèm bảo hành.

ONLYOFFICE là nhãn hiệu của Ascensio System SIA. Tên và logo Revotek là nhãn hiệu của Công ty TNHH Giải pháp và Dịch vụ Revotek; giấy phép mã nguồn không cấp quyền dùng các nhãn hiệu này.
