/*
 * Copyright (C) Công ty TNHH Giải pháp và Dịch vụ Revotek, 2026
 *
 * Part of Revotek Office, a modified version of ONLYOFFICE Desktop Editors
 * (Copyright (C) Ascensio System SIA). Licensed under the GNU Affero General
 * Public License version 3: https://www.gnu.org/licenses/agpl-3.0.html
 * Distributed WITHOUT ANY WARRANTY.
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#ifndef LICENSE_CONFIG_H
#define LICENSE_CONFIG_H

// Máy chủ key và khóa công khai CHẠY THỬ. Bản phát hành đặt biến môi trường
// RVK_KEY_SERVER và RVK_KEY_PUBLIC khi build (xem defaults.pri).
#ifndef REVOTEK_KEY_SERVER
# define REVOTEK_KEY_SERVER "http://127.0.0.1:8765"
#endif
#ifndef REVOTEK_KEY_PUBLIC
# define REVOTEK_KEY_PUBLIC "MCowBQYDK2VwAyEAf2aJoepcIoSljOpwtKDjqA3eI9OpOQmaCnnXxL39Y0g="
#endif

#define REVOTEK_SUPPORT_PHONE "0906 199 055"
#define REVOTEK_TRIAL_DAYS 30
#define REVOTEK_REMIND_FROM_DAY 21
#define REVOTEK_RENEW_DAYS 30           // từ mấy ngày trước hạn key thì tự hỏi máy chủ hạn mới và hiện mục Gia hạn
#define REVOTEK_RENEW_REMIND_DAYS 7     // từ mấy ngày trước hạn key thì hiện cửa sổ nhắc lúc mở

#endif // LICENSE_CONFIG_H
