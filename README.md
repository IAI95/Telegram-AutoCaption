<p align="center">
  <img src="src/icon.svg" width="92" alt="Telegram AutoCaption">
</p>
<h1 align="center">Telegram AutoCaption</h1>

<p align="center">
  Drop videos into the app. Each goes to the open Telegram chat with its filename as the caption.
</p>
<p align="center" dir="rtl">
  ویدئوها را روی برنامه رها کنید. هر ویدئو با نام فایل، بدون پسوند، در یک پست جداگانه به چت باز تلگرام فرستاده می‌شود.
</p>

<p align="center">
  <strong><a href="https://github.com/IAI95/Telegram-AutoCaption/releases/download/v1.0.1/Telegram-AutoCaption-1.0.1-Win64.msi">Download for Windows · دانلود مستقیم برای ویندوز</a></strong><br>
  Version 1.0.1 · Windows 10 / 11 · 64-bit · MSI<br>
  <a href="#english">English guide</a> · <a href="#persian">راهنمای فارسی</a> · <a href="#screenshots">Screenshots · تصاویر</a>
</p>

| English | فارسی |
| :---: | :---: |
| [![Telegram AutoCaption in English with three captions in the video queue](docs/screenshots/queue-en.png)](docs/screenshots/queue-en.png) | [![صف سه ویدئو با نام‌های فارسی و انگلیسی در رابط فارسی برنامه](docs/screenshots/queue-fa.png)](docs/screenshots/queue-fa.png) |

<h2 id="persian" dir="rtl">راهنمای فارسی</h2>

<div dir="rtl">

اگر در حالت فشردهٔ تلگرام نام ویدئو در کپشن نمی‌آید، کافی است یک یا چند ویدئو را روی برنامه رها کنید. برای نمونه، کپشن فایل <bdi>قسمت ۱۲.mp4</bdi> می‌شود <strong>قسمت ۱۲</strong>. نقطه‌های داخل نام فایل حفظ می‌شوند.

<p><strong>تغییرات نسخهٔ ۱٫۰٫۱</strong> — خطای ۲۳ هنگام کپی نام‌هایی مثل <bdi>Match 🧤⚽️.mp4</bdi> رفع شد. اگر تلگرام فقط نشانهٔ نامرئی نمایش ایموجی را تغییر دهد، بررسی کپشن ادامه پیدا می‌کند. نام فایل اصلی دست‌نخورده می‌ماند.</p>

<p><strong>ارسال بلافاصله و بدون تأیید شروع می‌شود.</strong> بار اول یک ویدئوی کوتاه را در «پیام‌های ذخیره‌شده» امتحان کنید.</p>

<ol>
<li>نسخهٔ قبلی را ببندید. <a href="https://github.com/IAI95/Telegram-AutoCaption/releases/download/v1.0.1/Telegram-AutoCaption-1.0.1-Win64.msi">فایل نصبی ویندوز</a> را اجرا کنید و برنامه را از دسکتاپ یا منوی شروع باز کنید.</li>
<li>فقط یک پنجرهٔ تلگرام دسکتاپ باز بگذارید. وارد چت، گروه یا کانال مقصد شوید و مطمئن شوید که کادر پیام خالی است. جست‌وجو، ویرایش پیام و پیش‌نمایش قبلی را ببندید.</li>
<li>حالت ارسال فشرده را در خود تلگرام انتخاب کنید. اگر با <kbd>Ctrl+Enter</kbd> پیام می‌فرستید، گزینهٔ مربوط را در برنامه فعال کنید.</li>
<li>ویدئوها را روی پنجره بکشید و رها کنید. تا پایان صف، تلگرام را در پیش‌زمینه نگه دارید و از ماوس، صفحه‌کلید و کلیپ‌بورد استفاده نکنید.</li>
</ol>

<p><strong>توقف و پاک کردن صف</strong> — برای توقف <kbd>Esc</kbd> را بزنید. «خالی کردن صف» با یک کلیک ادامهٔ کار را متوقف و فهرست را پاک می‌کند. فایل‌های اصلی و آپلودهایی که به تلگرام تحویل داده شده‌اند تغییری نمی‌کنند. پیش از تکرار، چت و پیش‌نمایش را بررسی کنید.</p>

<p><strong>زبان</strong> — اگر زبان نمایش ویندوز فارسی باشد، برنامه به فارسی باز می‌شود. برای زبان‌های دیگر، انگلیسی را نشان می‌دهد. با پرچم شیر و خورشید ایران یا پرچم آمریکا کنار «راهنما» زبان همین اجرا را عوض کنید. تغییر زبان روی متن کپشن اثری ندارد.</p>

<p><strong>نحوهٔ کار</strong> — برنامه از کلیپ‌بورد ویندوز برای درج و بررسی نام فایل استفاده می‌کند. اگر برنامه نتواند متن کپشن را تأیید کند، صف متوقف می‌شود. در پایان تلاش می‌کند محتوای قبلی کلیپ‌بورد را برگرداند. بازیابی همهٔ قالب‌ها تضمین نمی‌شود. به ربات، کلید API یا ورود دوباره به تلگرام نیازی نیست.</p>

<p>پایان صف به معنی پایان آپلود روی سرور نیست. تلگرام را متصل نگه دارید. فایل نصب امضای دیجیتال ندارد. آزمون‌ها با شبیه‌ساز آفلاین انجام شده‌اند و ارسال واقعی در تلگرام آزمایش نشده است.</p>

</div>

<h2 id="english">English guide</h2>

When Telegram Desktop sends a compressed video, its filename may be missing from the caption. Telegram AutoCaption uses the filename without its last extension. For example, <code>Travel Diary.01.mkv</code> becomes <strong>Travel Diary.01</strong>. It preserves Persian text, spaces and dots.

**New in 1.0.1** — Fixed error 23 when Telegram adds or removes an emoji presentation selector in a name such as <code>Match 🧤⚽️.mp4</code>. The app still checks the actual emoji and the full caption.

**Dropping files starts sending immediately, without a confirmation prompt.** Try one short video in **Saved Messages** first.

1. Close any older version. Run the [Windows installer](https://github.com/IAI95/Telegram-AutoCaption/releases/download/v1.0.1/Telegram-AutoCaption-1.0.1-Win64.msi) and launch the app from your desktop or Start menu.
2. Open the destination chat, group or channel in a single Telegram Desktop window. Leave the message field empty and close search, edits and old previews.
3. Select compressed video mode in Telegram. If you normally send with <kbd>Ctrl+Enter</kbd>, check the corresponding box in the app.
4. Drop one or more videos onto the app. Keep Telegram in front and avoid using the keyboard, mouse or clipboard until the queue finishes.

**Queue controls** — Press <kbd>Esc</kbd> to stop. **Clear queue** also empties the list in one click. Your original files and uploads already handed to Telegram are unaffected. Check the chat and any remaining preview before retrying.

**Language** — The app starts in Persian when the Windows display language is Persian and in English otherwise. Select the Iranian Lion and Sun flag or the US flag beside **Help** to change the language for this session. Captions keep their original text.

**How it works** — The app uses the Windows clipboard to enter the filename and check the caption before submitting. If it cannot verify the text, it stops the queue. It tries to restore the previous clipboard contents, though some formats may be lost. It uses your existing Telegram Desktop session without a bot, API key or separate login.

A finished queue does not confirm completed uploads. Keep Telegram connected. Telegram controls video compression and format support.

<h2 id="screenshots">Screenshots · تصاویر برنامه</h2>

| English | فارسی |
| :---: | :---: |
| [![Drop area and empty queue](docs/screenshots/english.png)](docs/screenshots/english.png) | [![صفحهٔ اصلی و محل رها کردن ویدئوها](docs/screenshots/persian.png)](docs/screenshots/persian.png) |
| [![Built-in help in English](docs/screenshots/help-en.png)](docs/screenshots/help-en.png) | [![راهنمای فارسی داخل برنامه](docs/screenshots/help-fa.png)](docs/screenshots/help-fa.png) |

### Build and verification

- [Windows installer and release notes](https://github.com/IAI95/Telegram-AutoCaption/releases/tag/v1.0.1) · [Direct mirror · لینک جایگزین](https://raw.githubusercontent.com/IAI95/Telegram-AutoCaption/main/downloads/Telegram-AutoCaption-1.0.1-Win64.msi) · [SHA-256 checksum](SHA256SUMS.txt)
- [Build the C++17 app with Zig 0.14.1](src/BUILD.txt) · [Filename tests](src/name_test.cpp)
- [Unicode emoji data license](src/UNICODE-LICENSE.txt) · [Emoji ranges](src/emoji_ranges.inc)
- The installer is unsigned. Installation, queue handling and caption checks were tested under Wine with an offline Qt simulator. The screenshots show the actual app with sample filenames. Live Telegram delivery has not been verified.

Independent project, unaffiliated with Telegram.

[**#Telegram**](https://github.com/topics/telegram) [**#TelegramDesktop**](https://github.com/topics/telegram-desktop) [**#TelegramAutomation**](https://github.com/topics/telegram-automation) [**#VideoUpload**](https://github.com/topics/video-upload) [**#BatchUpload**](https://github.com/topics/batch-upload) [**#DragAndDrop**](https://github.com/topics/drag-and-drop) [**#Windows**](https://github.com/topics/windows) [**#Farsi**](https://github.com/topics/farsi)

<p dir="rtl">#تلگرام #تلگرام_دسکتاپ #کپشن_خودکار #ارسال_ویدئو #ویندوز</p>
