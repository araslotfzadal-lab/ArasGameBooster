/* Aras Game Booster v3 - by Aras Developer
 * Fully automatic game booster for Windows 7 .. 11 (32-bit exe, runs on 32/64-bit Windows)
 */
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define _WIN32_WINNT 0x0601
#define COBJMACROS
#include <windows.h>
#include <srrestoreptapi.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <wbemcli.h>
#include <urlmon.h>
#include <wincrypt.h>
#include <evntrace.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

#define T(id) (g_msg[id][g_lang])
#define LOGMAX 10
#define ID_RESTORE 101
#define ID_ADD 102
#define ID_LIST 103
#define APPW 760
#define APPH 680
static float g_s = 1.0f, g_dpi = 1.0f;       /* window scale (fits small screens) and monitor DPI scale */
#define SC(v) ((int)((v) * g_s + 0.5f))
#define SD(v) ((int)((v) * g_dpi + 0.5f))
#define REG_APP L"Software\\ArasDeveloper\\GameBooster"
#include <windows.h>
#include <dwmapi.h>
int CompanionUsesNetwork(unsigned long pid);
#include <netfw.h>
#include <ctype.h>
#include <wctype.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <wincrypt.h>
void CompanionSweep(void); void CompanionStart(HINSTANCE); void CompanionShow(void); void CompanionRemoveAll(void); int CompanionCli(void);
static HWND g_btnComp;

/* ---------- globals ---------- */
static int g_lang = 0; /* 0 fa, 1 en, 2 tr, 3 az */
static HWND g_hwnd, g_btnAdd, g_btnRestore, g_btnList, g_overlay;
static CRITICAL_SECTION g_cs;
static HFONT fNorm, fBold, fBig, fTitle, fSmall;

typedef struct { wchar_t name[128]; DWORD64 vramMB; int integrated; int keyIdx; } GPU;
static GPU g_gpu[8];
static int g_ngpu = 0, g_best = -1;
static wchar_t g_cpu[128];
static int g_cores = 1;
static DWORDLONG g_ramMB = 0;
static int g_sysHdd = -1; /* -1 unknown, 0 SSD, 1 HDD */
static wchar_t g_sysDrive = L'C';
static int g_tier = 1; /* 0 low, 1 mid, 2 high */
static int g_laptop = 0;
static DWORD g_build = 0;
static volatile LONG g_ready = 0;

/* user options (persisted in registry) */
static int g_optOverlay = 1, g_optTune = 1, g_optDeep = 1, g_optReg = 1, g_optSpoof = 0, g_optDxvk = 0, g_optCompress = 0, g_optAutostart = 0;

static volatile LONG g_tempC = -1, g_capPct = 100, g_load = 0;
static volatile LONG g_tuned = 0, g_learnedCount = 0, g_shaderMB = 0;

/* ---------- translations: 0 = Persian, 1 = English, 2 = Turkish (Turkey), 3 = Azerbaijani (Latin) ---------- */
#define MSGS(X) \
X(M_ANALYZING, L"در حال تحلیل سخت‌افزار و بهینه‌سازی...", L"Analyzing hardware and optimizing...", L"Donanım analiz ediliyor ve optimize ediliyor...", L"Avadanlıq analiz edilir və optimallaşdırılır...") \
X(M_BOOST_ACTIVE, L"بوست فعال:", L"Boost ACTIVE:", L"Boost AKTİF:", L"Boost AKTİVDİR:") \
X(M_WAITING, L"در انتظار اجرای بازی... (کاملاً خودکار)", L"Waiting for a game... (fully automatic)", L"Oyun bekleniyor... (tamamen otomatik)", L"Oyun gözlənilir... (tam avtomatik)") \
X(M_AVG, L"میانگین:", L"Average:", L"Ortalama:", L"Orta:") \
X(M_ATTACH, L"FPS: در حال اتصال به بازی...", L"FPS: attaching to the game...", L"FPS: oyuna bağlanılıyor...", L"FPS: oyuna qoşulur...") \
X(M_TIER, L"سطح بهینه‌سازی:", L"Optimization tier:", L"Optimizasyon seviyesi:", L"Optimallaşdırma səviyyəsi:") \
X(M_TIER_LOW, L"سبک (سیستم ضعیف)", L"Low-end", L"Düşük (zayıf sistem)", L"Aşağı (zəif sistem)") \
X(M_TIER_MID, L"متوسط", L"Mid-range", L"Orta", L"Orta") \
X(M_TIER_HIGH, L"قدرتمند", L"High-end", L"Yüksek (güçlü sistem)", L"Yüksək (güclü sistem)") \
X(M_LEARNED, L"بازی‌های یادگرفته‌شده:", L"Learned games:", L"Öğrenilen oyunlar:", L"Öyrənilən oyunlar:") \
X(M_HW_TITLE, L"سخت‌افزار شناسایی‌شده", L"Detected hardware", L"Algılanan donanım", L"Aşkarlanan avadanlıq") \
X(M_CORES, L"هستهٔ منطقی", L"logical cores", L"mantıksal çekirdek", L"məntiqi nüvə") \
X(M_AUTOSEL, L"  ✔ انتخاب خودکار", L"  ✔ auto-selected", L"  ✔ otomatik seçildi", L"  ✔ avtomatik seçildi") \
X(M_SYSDRV, L"درایو ویندوز", L"System drive", L"Sistem sürücüsü", L"Sistem diski") \
X(M_HDD_ON, L"HDD — حالت مخصوص هارددیسک فعال", L"HDD — HDD-optimized mode ON", L"HDD — HDD optimizasyon modu AÇIK", L"HDD — HDD optimallaşdırma rejimi AÇIQ") \
X(M_SSD_OK, L"SSD — بدون اشغال رم، بدون محدودیت", L"SSD — no RAM caching, no limits", L"SSD — RAM önbelleği yok, sınırlama yok", L"SSD — RAM keşi yoxdur, məhdudiyyət yoxdur") \
X(M_DRV_UNK, L"نامشخص (مثل HDD رفتار می‌شود)", L"unknown (treated as HDD)", L"bilinmiyor (HDD gibi ele alınır)", L"bilinmir (HDD kimi qəbul edilir)") \
X(M_L_TEMP, L"دمای CPU:", L"CPU temp:", L"CPU sıcaklığı:", L"CPU temperaturu:") \
X(M_L_LIMIT, L"سقف CPU:", L"CPU limit:", L"CPU sınırı:", L"CPU limiti:") \
X(M_L_LOAD, L"بار CPU:", L"CPU load:", L"CPU yükü:", L"CPU yükü:") \
X(M_NOSENSOR, L"(بدون حسگر)", L"(no sensor)", L"(sensör yok)", L"(sensor yoxdur)") \
X(M_GUARD_IDLE, L"مدیریت دما و پردازنده: هنگام بازی فعال می‌شود", L"Thermal & CPU guard: activates while gaming", L"Isı ve işlemci koruması: oyun sırasında devreye girer", L"İstilik və prosessor qoruması: oyun zamanı aktivləşir") \
X(M_SHADER, L"کش شیدر:", L"Shader cache:", L"Shader önbelleği:", L"Shader keşi:") \
X(M_MB_SAFE, L"مگابایت (محافظت می‌شود)", L"MB (kept safe)", L"MB (korunuyor)", L"MB (qorunur)") \
X(M_PROTECTED, L"این بازی سامانهٔ ضدتقلب دارد — فقط بهینه‌سازی‌های امن فعال است", L"This game has anti-cheat — only safe optimizations are active", L"Bu oyunda hile önleme sistemi var — sadece güvenli optimizasyonlar aktif", L"Bu oyunda hiləyə qarşı sistem var — yalnız təhlükəsiz optimallaşdırmalar aktivdir") \
X(M_T_DXVK, L"DXVK خودکار (رندر سریع‌تر، بازی را آفلاین نگه می‌دارد)", L"Auto DXVK (faster rendering, keeps the game offline)", L"Otomatik DXVK (daha hızlı render, oyunu çevrimdışı tutar)", L"Avtomatik DXVK (daha sürətli render, oyunu oflayn saxlayır)") \
X(M_DXVK_ON, L"DXVK فعال — رندر Vulkan، اتصال اینترنت این بازی قطع است", L"DXVK active — Vulkan rendering, this game's internet is blocked", L"DXVK aktif — Vulkan render, bu oyunun interneti engellendi", L"DXVK aktivdir — Vulkan render, bu oyunun interneti bloklanıb") \
X(L_DXVK_ON, L"DXVK برای %ls نصب شد (رندر Vulkan) و اینترنت این بازی قطع شد تا آفلاین بماند", L"DXVK installed for %ls (Vulkan rendering) and its internet was blocked to keep it offline", L"%ls için DXVK kuruldu (Vulkan render) ve çevrimdışı kalması için interneti engellendi", L"%ls üçün DXVK quruldu (Vulkan render) və oflayn qalması üçün interneti bloklandı") \
X(L_DXVK_OFF, L"DXVK برداشته شد و اینترنت بازی به حالت اول برگشت", L"DXVK removed and the game's internet access restored", L"DXVK kaldırıldı ve oyunun internet erişimi geri yüklendi", L"DXVK silindi və oyunun internet girişi bərpa edildi") \
X(L_DXVK_SKIP_OWN, L"DXVK اعمال نشد: این بازی خودش فایل‌های d3d/dxgi دارد (برای جلوگیری از تداخل)", L"DXVK skipped: this game already ships its own d3d/dxgi files (to avoid conflicts)", L"DXVK uygulanmadı: oyun zaten kendi d3d/dxgi dosyalarına sahip (çakışmayı önlemek için)", L"DXVK tətbiq edilmədi: oyunun özünün d3d/dxgi faylları var (toqquşmanın qarşısını almaq üçün)") \
X(L_DXVK_NOTOOL, L"آماده‌سازی فایل‌های DXVK ناموفق بود", L"Could not unpack the DXVK files", L"DXVK dosyaları hazırlanamadı", L"DXVK faylları hazırlanmadı") \
X(L_FW_BAD, L"هشدار: فایروال ویندوز مسدودسازی را تضمین نمی‌کند؛ DXVK پس از بستن بازی برداشته می‌شود", L"Warning: Windows Firewall cannot block this game; DXVK will be removed after it closes", L"Uyarı: güvenlik duvarı oyunu engelleyemiyor; DXVK oyun kapanınca kaldırılacak", L"Xəbərdarlıq: firewall oyunu bloklaya bilmir; DXVK oyun bağlananda silinəcək") \
X(L_DXVK_BLOCKED, L"دانلود DXVK ممکن نشد (گیت‌هاب در دسترس نیست؟) — یک VPN روشن کن، یا لینک جایگزین را در %ls بگذار", L"Could not download DXVK (GitHub unreachable?) — turn on a VPN, or put an alternate link in %ls", L"DXVK indirilemedi (GitHub erişilemiyor mu?) — bir VPN açın veya %ls dosyasına alternatif bir bağlantı koyun", L"DXVK yüklənə bilmədi (GitHub əlçatan deyil?) — VPN aç, ya da %ls faylına alternativ keçid qoy") \
X(M_LOW1, L"1% پایین:", L"1% low:", L"%1 düşük:", L"%1 aşağı:") \
X(L_DEFRAG, L"چیدمان فایل‌های پرکاربرد بازی روی دیسک بهینه شد (%d فایل، کم‌اولویت)", L"Layout of the game's frequently-used files optimized on disk (%d files, idle priority)", L"Oyunun sık kullanılan dosyalarının disk üzerindeki yerleşimi iyileştirildi (%d dosya, düşük öncelik)", L"Oyunun tez-tez istifadə olunan fayllarının diskdəki düzülüşü yaxşılaşdırıldı (%d fayl, aşağı prioritet)") \
X(L_REFRESH, L"نرخ تازه‌سازی مانیتور روی %d هرتز تنظیم شد (قبلاً %d هرتز)", L"Monitor refresh rate set to %d Hz (was %d Hz)", L"Monitör tazeleme hızı %d Hz olarak ayarlandı (önceden %d Hz idi)", L"Monitorun yeniləmə tezliyi %d Hs təyin edildi (əvvəl %d Hs idi)") \
X(L_HAGS, L"زمان‌بندی گرافیک شتاب‌دهی‌شده (HAGS) فعال شد — بعد از ری‌استارت بعدی ویندوز اعمال می‌شود", L"Hardware-accelerated GPU scheduling (HAGS) enabled — takes effect after your next Windows restart", L"Donanım hızlandırmalı GPU zamanlaması (HAGS) etkinleştirildi — sonraki Windows yeniden başlatmasında devreye girer", L"Aparat sürətləndirməli GPU planlaması (HAGS) aktivləşdirildi — növbəti Windows yenidən başlatmada aktivləşəcək") \
X(L_NOTIFYOFF, L"اعلان‌های ویندوز حین بازی بی‌صدا شدند", L"Windows notifications silenced while gaming", L"Oyun sırasında Windows bildirimleri sessize alındı", L"Oyun zamanı Windows bildirişləri səssizə alındı") \
X(L_SVCPAUSE, L"سرویس‌های SysMain و Search موقتاً متوقف شدند", L"SysMain and Search paused temporarily", L"SysMain ve Search geçici olarak duraklatıldı", L"SysMain və Search müvəqqəti dayandırıldı") \
X(M_BTN_LIST, L"لیست بازی‌های یادگرفته‌شده", L"Learned games list", L"Öğrenilen oyunlar listesi", L"Öyrənilən oyunlar siyahısı") \
X(M_GW_TITLE, L"بازی‌های یادگرفته‌شده", L"Learned games", L"Öğrenilen oyunlar", L"Öyrənilən oyunlar") \
X(M_GW_REMOVE, L"حذف از لیست", L"Remove from list", L"Listeden kaldır", L"Siyahıdan sil") \
X(M_GW_CLOSE, L"بستن", L"Close", L"Kapat", L"Bağla") \
X(M_GW_RUNS, L"اجرا", L"runs", L"çalıştırma", L"işə salma") \
X(M_GW_NONE, L"هنوز هیچ بازی‌ای یادگرفته نشده", L"No games learned yet", L"Henüz hiç oyun öğrenilmedi", L"Hələ heç bir oyun öyrənilməyib") \
X(L_BGLEARN, L"%d برنامهٔ پس‌زمینه از تجربهٔ قبلی به‌عنوان «مزاحم بازی» شناخته و از ابتدا کم‌اولویت شدند", L"%d background apps recognized from past sessions as game-disruptive and lowered from the start", L"%d arka plan uygulaması önceki oturumlardan oyunu aksattığı öğrenildi ve baştan düşük önceliğe alındı", L"%d arxa plan proqramı əvvəlki seanslardan oyunu pozduğu öyrənildi və əvvəldən aşağı prioritetə salındı") \
X(L_PROTECTED, L"سامانهٔ ضدتقلب شناسایی شد (%ls) — Deep patcher و VRAM spoofer برای این بازی غیرفعال ماندند", L"Anti-cheat detected (%ls) — Deep patcher and VRAM spoofer stayed off for this game", L"Hile önleme sistemi algılandı (%ls) — Deep patcher ve VRAM spoofer bu oyun için kapalı kaldı", L"Hiləyə qarşı sistem aşkarlandı (%ls) — Deep patcher və VRAM spoofer bu oyun üçün söndürülü qaldı") \
X(M_OPT_TITLE, L"تنظیمات و ماژول‌ها", L"Options & modules", L"Ayarlar ve modüller", L"Ayarlar və modullar") \
X(M_T_OVERLAY, L"FPS داخل بازی (Ctrl+Alt+F)", L"In-game FPS (Ctrl+Alt+F)", L"Oyun içi FPS (Ctrl+Alt+F)", L"Oyunda FPS (Ctrl+Alt+F)") \
X(M_T_TUNE, L"گرافیک خودکار + فول‌اسکرین", L"Auto graphics + fullscreen fix", L"Otomatik grafik + tam ekran", L"Avto qrafika + tam ekran") \
X(M_T_DEEP, L"Deep config patcher (تنظیمات پنهان)", L"Deep config patcher (hidden settings)", L"Deep config patcher (gizli ayarlar)", L"Deep config patcher (gizli ayarlar)") \
X(M_T_REG, L"بهینه‌ساز ریجستری و درایور", L"Registry & driver optimizer", L"Kayıt defteri ve sürücü iyileştirici", L"Reyestr və drayver optimallaşdırıcı") \
X(M_T_SPOOF, L"VRAM spoofer (ریجستری/WMI)", L"VRAM spoofer (registry/WMI)", L"VRAM spoofer (kayıt defteri/WMI)", L"VRAM spoofer (reyestr/WMI)") \
X(M_T_COMPRESS, L"فشرده‌سازی هوشمند فایل بازی", L"Smart game-file compression", L"Akıllı oyun dosyası sıkıştırma", L"Ağıllı oyun faylı sıxışdırma") \
X(M_T_AUTOSTART, L"اجرا همراه ویندوز", L"Start with Windows", L"Windows ile başlat", L"Windows ilə başlat") \
X(M_BTN_ADD, L"افزودن دستی بازی...", L"Add game manually...", L"Oyunu elle ekle...", L"Oyunu əl ilə əlavə et...") \
X(M_BTN_RESTORE, L"بازگردانی تنظیمات اصلی", L"Restore original settings", L"Orijinal ayarları geri yükle", L"Orijinal ayarları bərpa et") \
X(M_LOG_TITLE, L"گزارش عملیات", L"Activity log", L"İşlem günlüğü", L"Əməliyyat jurnalı") \
X(M_PICK, L"انتخاب فایل اجرایی بازی", L"Select the game's executable", L"Oyunun çalıştırılabilir dosyasını seçin", L"Oyunun icra faylını seçin") \
X(M_OV_HIDDEN, L"FPS روی تصویر در فول‌اسکرین اختصاصی پنهان است (تا بازی فول‌اسکرین بماند)", L"On-screen FPS is hidden in exclusive fullscreen (keeps the game fullscreen)", L"Özel tam ekranda ekran üstü FPS gizli (oyun tam ekranda kalsın diye)", L"Xüsusi tam ekranda ekran üstü FPS gizlədilib (oyun tam ekranda qalsın deyə)") \
X(L_RP_OK, L"نقطهٔ بازیابی ویندوز ساخته شد", L"Windows restore point created", L"Windows geri yükleme noktası oluşturuldu", L"Windows bərpa nöqtəsi yaradıldı") \
X(L_RP_FAIL, L"نقطهٔ بازیابی ساخته نشد (System Protection خاموش است؟)", L"Restore point failed (is System Protection off?)", L"Geri yükleme noktası oluşturulamadı (Sistem Koruması kapalı mı?)", L"Bərpa nöqtəsi yaradılmadı (System Protection bağlıdır?)") \
X(L_BATTERY, L"لپ‌تاپ روی باتری است — برای کارایی کامل شارژر را وصل کنید", L"Laptop is on battery — plug in the charger for full performance", L"Dizüstü pilde çalışıyor — tam performans için şarj aletini takın", L"Noutbuk batareyadadır — tam performans üçün adapteri qoşun") \
X(L_LOWDISK, L"فضای خالی درایو ویندوز کم است (%d گیگابایت) — می‌تواند باعث مکث بازی شود", L"Windows drive is almost full (%d GB free) — this can cause stutter", L"Windows sürücüsünde yer az (%d GB boş) — takılmaya neden olabilir", L"Windows diskində yer azdır (%d GB boş) — donmalara səbəb ola bilər") \
X(M_CONFIRM, L"همهٔ تغییراتی که برنامه داده به حالت اول برگردد؟", L"Revert every change the program made?", L"Programın yaptığı tüm değişiklikler geri alınsın mı?", L"Proqramın etdiyi bütün dəyişikliklər geri qaytarılsın?") \
X(L_READY, L"آماده است — فقط بازی را اجرا کنید، بقیه کارها خودکار انجام می‌شود", L"Ready — just launch your game, everything else is automatic", L"Hazır — sadece oyunu başlatın, gerisi otomatik", L"Hazırdır — sadəcə oyunu işə salın, qalanı avtomatikdir") \
X(L_BESTGPU, L"بهترین گرافیک انتخاب شد: %ls", L"Best GPU selected: %ls", L"En iyi GPU seçildi: %ls", L"Ən yaxşı GPU seçildi: %ls") \
X(L_GPUPREF, L"برای بازی‌ها قوی‌ترین کارت گرافیک انتخاب شد", L"Strongest GPU selected for your games", L"Oyunlar için en güçlü ekran kartı seçildi", L"Oyunlar üçün ən güclü video kart seçildi") \
X(L_TUNED, L"تنظیمات گرافیک/فول‌اسکرین %d فایل بازی بهینه شد (اول پشتیبان‌گیری شد)", L"Graphics/fullscreen settings of %d game files tuned (backed up first)", L"%d oyun dosyasının grafik/tam ekran ayarı optimize edildi (önce yedeklendi)", L"%d oyun faylının qrafika/tam ekran ayarı optimallaşdırıldı (əvvəl ehtiyat nüsxə alındı)") \
X(L_DEEP, L"Deep patcher: تنظیمات پنهان %d بازی اصلاح شد (سایه، تراکم گیاهان، HDR و ...)", L"Deep patcher: hidden settings of %d games patched (shadows, foliage density, HDR...)", L"Deep patcher: %d oyunun gizli ayarları düzenlendi (gölge, bitki yoğunluğu, HDR...)", L"Deep patcher: %d oyunun gizli ayarları düzəldildi (kölgə, bitki sıxlığı, HDR...)") \
X(L_TEMPCLEAN, L"پاک‌سازی فایل‌های موقت قدیمی: %d مگابایت آزاد شد", L"Old temp files cleaned: %d MB freed", L"Eski geçici dosyalar temizlendi: %d MB boşaltıldı", L"Köhnə müvəqqəti fayllar təmizləndi: %d MB boşaldıldı") \
X(L_DETECTED, L"بازی شناسایی شد: %ls — اولویت CPU/دیسک بالا رفت، همهٔ هسته‌ها بیدار، تایمر دقیق، پروفایل پرقدرت فعال شد", L"Game detected: %ls — CPU/disk priority up, all cores awake, precise timer, high-performance plan on", L"Oyun algılandı: %ls — CPU/disk önceliği arttı, tüm çekirdekler uyanık, hassas zamanlayıcı, yüksek performans planı açık", L"Oyun aşkarlandı: %ls — CPU/disk prioriteti artdı, bütün nüvələr oyaq, dəqiq taymer, yüksək performans planı aktiv") \
X(L_LEARNEDNEW, L"بازی جدید یاد گرفته شد و بوست شد: %ls", L"New game learned and boosted: %ls", L"Yeni oyun öğrenildi ve hızlandırıldı: %ls", L"Yeni oyun öyrənildi və sürətləndirildi: %ls") \
X(L_LOWBG, L"%d برنامهٔ پس‌زمینه (آپدیتر/همگام‌ساز) کم‌اولویت شد", L"%d background apps (updaters/sync) set to low priority", L"%d arka plan uygulaması (güncelleyici/senkron) düşük önceliğe alındı", L"%d arxa plan proqramı (yeniləyici/sinxron) aşağı prioritetə salındı") \
X(L_RAMFREED, L"رم برای بازی آزاد شد (%d برنامهٔ پس‌زمینه سبک شد)", L"RAM freed for the game (%d background apps trimmed)", L"Oyun için RAM boşaltıldı (%d arka plan uygulaması küçültüldü)", L"Oyun üçün RAM boşaldıldı (%d arxa plan proqramı yüngülləşdirildi)") \
X(L_LOWRAM, L"رم کم بود — حافظهٔ %d برنامهٔ پس‌زمینه سبک شد", L"Low RAM — trimmed memory of %d background apps", L"RAM azaldı — %d arka plan uygulamasının belleği küçültüldü", L"RAM azaldı — %d arxa plan proqramının yaddaşı yüngülləşdirildi") \
X(L_HDDMODE, L"حالت هارددیسک: کش بازی در حال پیش‌بارگذاری است", L"HDD mode: game files being pre-cached", L"HDD modu: oyun dosyaları önceden önbelleğe alınıyor", L"HDD rejimi: oyun faylları öncədən keşlənir") \
X(L_SSDMODE, L"SSD شناسایی شد — رم برای کش اشغال نمی‌شود (لازم نیست)", L"SSD detected — RAM is not used for caching (not needed)", L"SSD algılandı — RAM önbellek için kullanılmıyor (gerek yok)", L"SSD aşkarlandı — RAM keşləmə üçün istifadə edilmir (lazım deyil)") \
X(L_PRELOAD, L"%d مگابایت از فایل‌های بازی و کش شیدر برای لود سریع‌تر آماده شد", L"%d MB of game and shader-cache files pre-cached for faster loading", L"Daha hızlı yükleme için %d MB oyun ve shader önbellek dosyası hazırlandı", L"Daha sürətli yükləmə üçün %d MB oyun və shader keş faylı hazırlandı") \
X(L_THERM_HOT, L"مدیریت دما: سقف پردازنده روی %d٪ (گرمای زیاد)", L"Thermal guard: CPU limited to %d%% (running hot)", L"Isı koruması: CPU %%%d ile sınırlandı (aşırı ısınma)", L"İstilik qoruması: CPU %%%d ilə məhdudlaşdırıldı (həddindən artıq qızma)") \
X(L_THERM_OK, L"دما مناسب شد — سقف پردازنده دوباره ۱۰۰٪", L"Temperature OK — CPU limit back to 100%%", L"Sıcaklık normal — CPU sınırı tekrar %%100", L"Temperatur normaldır — CPU limiti yenidən %%100") \
X(L_CLOSED, L"بازی بسته شد — همهٔ تنظیمات سیستم به حالت اول برگشت", L"Game closed — all system settings restored", L"Oyun kapandı — tüm sistem ayarları eski haline döndü", L"Oyun bağlandı — bütün sistem ayarları əvvəlki vəziyyətə qayıtdı") \
X(L_CMP_START, L"فشرده‌سازی هوشمند فایل‌های بازی در پس‌زمینه شروع شد (کم‌اولویت)", L"Smart compression of game files started in the background (idle priority)", L"Oyun dosyalarının akıllı sıkıştırması arka planda başladı (düşük öncelik)", L"Oyun fayllarının ağıllı sıxışdırılması arxa planda başladı (aşağı prioritet)") \
X(L_CMP_DONE, L"فشرده‌سازی فایل‌های بازی تمام شد — فضای دیسک آزاد شد", L"Game files compressed — disk space saved", L"Oyun dosyaları sıkıştırıldı — disk alanı kazanıldı", L"Oyun faylları sıxışdırıldı — disk sahəsi qazanıldı") \
X(L_DECMP, L"فایل‌های فشرده‌شده به حالت اول برگشتند", L"Compressed game files restored to normal", L"Sıkıştırılan oyun dosyaları eski haline döndü", L"Sıxışdırılmış oyun faylları əvvəlki vəziyyətə qayıtdı") \
X(L_RESTORED, L"بازگردانی کامل شد: %d مورد به حالت اول برگشت و ماژول‌های خودکار خاموش شدند", L"Restore complete: %d items back to original, automatic modules switched off", L"Geri yükleme tamam: %d öğe eski haline döndü, otomatik modüller kapatıldı", L"Bərpa tamamlandı: %d element əvvəlki vəziyyətə qayıtdı, avtomatik modullar söndürüldü") \
X(L_REGOPT, L"بهینه‌ساز ریجستری/درایور: %d تنظیم روی حداکثر کارایی قفل شد (بعضی‌ها بعد از ری‌استارت اعمال می‌شوند)", L"Registry/driver optimizer: %d settings locked to max performance (some apply after a restart)", L"Kayıt defteri/sürücü iyileştirici: %d ayar maksimum performansa kilitlendi (bazıları yeniden başlatmadan sonra etkinleşir)", L"Reyestr/drayver optimallaşdırıcı: %d ayar maksimum performansa kilidləndi (bəziləri yenidən başladıqdan sonra aktivləşir)") \
X(L_LAPTOP_SKIP, L"لپ‌تاپ شناسایی شد — قفل حداکثر کارایی درایور برای جلوگیری از داغی اعمال نشد", L"Laptop detected — driver max-performance lock skipped to avoid overheating", L"Dizüstü algılandı — aşırı ısınmayı önlemek için sürücü performans kilidi uygulanmadı", L"Noutbuk aşkarlandı — həddindən artıq qızmanın qarşısını almaq üçün drayver performans kilidi tətbiq edilmədi") \
X(L_SPOOF, L"VRAM spoofer: بازی‌هایی که از ریجستری/WMI می‌پرسند اکنون %d مگابایت VRAM می‌بینند", L"VRAM spoofer: games asking registry/WMI now see %d MB of VRAM", L"VRAM spoofer: kayıt defteri/WMI'ye bakan oyunlar artık %d MB VRAM görüyor", L"VRAM spoofer: reyestr/WMI-yə baxan oyunlar indi %d MB VRAM görür") \
X(L_SPOOF_OFF, L"VRAM spoofer خاموش شد — مقدار واقعی برگشت", L"VRAM spoofer off — real value restored", L"VRAM spoofer kapatıldı — gerçek değer geri yüklendi", L"VRAM spoofer söndürüldü — real dəyər bərpa edildi") \
X(L_MANUAL, L"بازی به‌صورت دستی اضافه شد: %ls", L"Game added manually: %ls", L"Oyun elle eklendi: %ls", L"Oyun əl ilə əlavə edildi: %ls") \
X(L_AI_ONLINE, L"هوش آراس: این بازی به اینترنت وصل می‌شود؛ برای امنیت حساب، DXVK و فایل‌های تزریقی برایش خاموش ماند", L"Aras AI: this game uses the network, so DXVK and injected files stay off to protect your account", L"Aras AI: bu oyun ağa bağlanıyor; hesap güvenliği için DXVK kapalı kalacak", L"Aras AI: bu oyun şəbəkəyə qoşulur; hesab təhlükəsizliyi üçün DXVK sönülü qalacaq") \
X(L_AI_OFFLINE, L"هوش آراس: یاد گرفتم این بازی آفلاین اجرا شده؛ از اجرای بعد ماژول‌های آفلاین مجازند", L"Aras AI: learned this game ran offline; offline modules are allowed from the next launch", L"Aras AI: oyunun çevrimdışı çalıştığı öğrenildi; çevrimdışı modüller sonraki açılışta etkin", L"Aras AI: oyunun oflayn işlədiyi öyrənildi; oflayn modullar növbəti açılışda aktivdir") \
X(L_AI_LOWER, L"هوش آراس: میانگین %d FPS بود؛ برای اجرای بعدیِ بازی‌های قابل‌تنظیم، گرافیک یک پله سبک‌تر می‌شود", L"Aras AI: average was %d FPS; graphics go one step lighter next launch (supported games)", L"Aras AI: ortalama %d FPS; desteklenen oyunlarda grafik bir kademe hafifletilecek", L"Aras AI: orta %d FPS; dəstəklənən oyunlarda qrafika bir pillə yüngülləşəcək") \
X(L_AI_HEAT, L"پیشنهاد: سیستم داغ کرد؛ فن و دریچه‌ها را تمیز کنید و زیر لپ‌تاپ باز باشد", L"Tip: the system ran hot; clean the fans and vents and give the laptop airflow", L"İpucu: sistem ısındı; fanları temizleyin ve hava akışı sağlayın", L"Məsləhət: sistem qızdı; ventilyatorları təmizləyin və hava axını yaradın") \
X(L_AI_STUTTER, L"پیشنهاد: افت‌های لحظه‌ای زیاد بود (1%% low = %d)؛ مرورگر و برنامه‌های اضافه را ببندید", L"Tip: heavy stutter (1%% low = %d); close the browser and extra apps", L"İpucu: takılma fazla (1%% low = %d); tarayıcıyı ve fazla uygulamaları kapatın", L"Məsləhət: ilişmə çoxdur (1%% low = %d); brauzeri və artıq proqramları bağlayın") \
X(L_AI_VRAM, L"پیشنهاد: بازی چند بار زود بسته شد؛ اگر آفلاین است می‌توانید VRAM spoofer را روشن کنید", L"Tip: a game quit early repeatedly; if it is offline you can switch on the VRAM spoofer", L"İpucu: oyun defalarca erken kapandı; çevrimdışıysa VRAM spoofer açılabilir", L"Məsləhət: oyun dəfələrlə tez bağlandı; oflayndırsa VRAM spoofer açıla bilər") \
X(L_PM_MISSING, L"فایل نمایش FPS کنار برنامه نیست یا تغییر کرده است (pm32.exe / pm64.exe)", L"FPS helper missing or modified beside the app (pm32.exe / pm64.exe)", L"FPS yardımcısı eksik veya değiştirilmiş (pm32.exe / pm64.exe)", L"FPS köməkçisi yoxdur və ya dəyişdirilib (pm32.exe / pm64.exe)") \
X(L_AUTO_APPLIED, L"هوش آراس: میانگین %d FPS بود؛ تنظیمات سنگینِ همین بازی را سبک کردم", L"Aras AI: average was %d FPS; lightened this game's heavy settings", L"Aras AI: ortalama %d FPS; bu oyunun ağır ayarları hafifletildi", L"Aras AI: orta %d FPS; bu oyunun ağır ayarları yüngülləşdirildi") \
X(L_AUTO_REVERT, L"هوش آراس: تغییر کمکی نکرد؛ تنظیمات اصلی بازی برگردانده شد", L"Aras AI: the change did not help; original game settings restored", L"Aras AI: değişiklik işe yaramadı; özgün ayarlar geri yüklendi", L"Aras AI: dəyişiklik kömək etmədi; ilkin ayarlar bərpa edildi") \
X(L_WEB, L"هوش آراس: درباره‌ی %ls اینترنتی تحقیق شد و تنظیم امن برایش انتخاب شد", L"Aras AI: researched %ls online and chose safe settings for it", L"Aras AI: %ls internetten araştırıldı ve güvenli ayarlar seçildi", L"Aras AI: %ls internetdə araşdırıldı və təhlükəsiz ayarlar seçildi") \
X(L_SCALING, L"مقیاس‌بندی تصویر روی «تمام‌صفحه» تنظیم شد (%d خروجی) — رزولوشن پایین‌تر هم کل صفحه را پر می‌کند", L"Display scaling set to full-screen (%d outputs) — lower resolutions now fill the screen", L"Ekran ölçeklendirme tam ekrana ayarlandı (%d çıkış) — düşük çözünürlükler artık ekranı doldurur", L"Ekran miqyaslaması tam ekrana təyin edildi (%d çıxış) — aşağı ayırdetmələr də ekranı doldurur")

#define X_ENUM(id, a, b, c, d) id,
#define X_ARR(id, a, b, c, d) { a, b, c, d },
enum { MSGS(X_ENUM) M_COUNT };
static const wchar_t *g_msg[M_COUNT][4] = { MSGS(X_ARR) };

typedef struct { int id, n, n2; wchar_t s[MAX_PATH]; } LogEnt;
static LogEnt g_log[LOGMAX];
static void LogE(int id, int n, int n2, const wchar_t *s) {
    EnterCriticalSection(&g_cs);
    memmove(&g_log[0], &g_log[1], sizeof(LogEnt) * (LOGMAX - 1));
    LogEnt *e = &g_log[LOGMAX - 1];
    e->id = id + 1; e->n = n; e->n2 = n2;
    if (s) { wcsncpy(e->s, s[0] ? s : L"?", MAX_PATH - 1); e->s[MAX_PATH - 1] = 0; } else e->s[0] = 0;
    LeaveCriticalSection(&g_cs);
    if (g_hwnd) InvalidateRect(g_hwnd, NULL, FALSE);
}
#define Log(id) LogE(id, 0, 0, NULL)
#define LogN(id, n) LogE(id, n, 0, NULL)
#define LogNN(id, n, n2) LogE(id, n, n2, NULL)
#define LogS(id, s) LogE(id, 0, 0, s)

/* ---------- registry helpers ---------- */
static void RegSetDword(HKEY root, const wchar_t *path, const wchar_t *name, DWORD v) {
    HKEY k;
    if (RegCreateKeyExW(root, path, 0, NULL, 0, KEY_SET_VALUE, NULL, &k, NULL) == 0) {
        RegSetValueExW(k, name, 0, REG_DWORD, (BYTE *)&v, 4);
        RegCloseKey(k);
    }
}
static void RegSetStr(HKEY root, const wchar_t *path, const wchar_t *name, const wchar_t *v) {
    HKEY k;
    if (RegCreateKeyExW(root, path, 0, NULL, 0, KEY_SET_VALUE, NULL, &k, NULL) == 0) {
        RegSetValueExW(k, name, 0, REG_SZ, (BYTE *)v, (DWORD)((wcslen(v) + 1) * 2));
        RegCloseKey(k);
    }
}
static DWORD RegGetDword(HKEY root, const wchar_t *path, const wchar_t *name, DWORD def) {
    HKEY k; DWORD v = def, sz = 4, t = 0;
    if (RegOpenKeyExW(root, path, 0, KEY_READ, &k) == 0) {
        if (RegQueryValueExW(k, name, 0, &t, (BYTE *)&v, &sz) != 0 || t != REG_DWORD) v = def;
        RegCloseKey(k);
    }
    return v;
}
static int RegGetStr(HKEY root, const wchar_t *path, const wchar_t *name, wchar_t *out, DWORD cch) {
    HKEY k; DWORD sz = cch * 2, t = 0; int ok = 0;
    out[0] = 0;
    if (RegOpenKeyExW(root, path, 0, KEY_READ, &k) == 0) {
        if (RegQueryValueExW(k, name, 0, &t, (BYTE *)out, &sz) == 0 && t == REG_SZ) { out[cch - 1] = 0; ok = 1; }
        RegCloseKey(k);
    }
    return ok;
}
static void RegDelValue(HKEY root, const wchar_t *path, const wchar_t *name) {
    HKEY k;
    if (RegOpenKeyExW(root, path, 0, KEY_SET_VALUE, &k) == 0) { RegDeleteValueW(k, name); RegCloseKey(k); }
}

static void LoadOptions(void) {
    g_optOverlay = (int)RegGetDword(HKEY_CURRENT_USER, REG_APP, L"Overlay", 1);
    g_optTune = (int)RegGetDword(HKEY_CURRENT_USER, REG_APP, L"AutoTune", 1);
    g_optDeep = (int)RegGetDword(HKEY_CURRENT_USER, REG_APP, L"Deep", 1);
    g_optReg = (int)RegGetDword(HKEY_CURRENT_USER, REG_APP, L"RegOpt", 1);
    g_optSpoof = (int)RegGetDword(HKEY_CURRENT_USER, REG_APP, L"Spoof", 0);
    g_optDxvk = (int)RegGetDword(HKEY_CURRENT_USER, REG_APP, L"Dxvk", 0);
    g_optCompress = (int)RegGetDword(HKEY_CURRENT_USER, REG_APP, L"Compress", 0);
    g_optAutostart = (int)RegGetDword(HKEY_CURRENT_USER, REG_APP, L"Autostart", 0);
}
static void SaveOption(const wchar_t *n, int v) { RegSetDword(HKEY_CURRENT_USER, REG_APP, n, (DWORD)v); }

/* ---------- small helpers ---------- */
static const wchar_t *BaseName(const wchar_t *p) {
    const wchar_t *s = wcsrchr(p, L'\\');
    return s ? s + 1 : p;
}
static DWORD FnvW(const wchar_t *s) {
    DWORD h = 2166136261u;
    for (; *s; s++) { h ^= (DWORD)towlower(*s); h *= 16777619u; }
    return h;
}
static void RunHidden(const wchar_t *cmdIn, DWORD prio, DWORD waitMs, HANDLE *outProc) {
    wchar_t cmd[1024]; wcsncpy(cmd, cmdIn, 1023); cmd[1023] = 0;
    STARTUPINFOW si; memset(&si, 0, sizeof si); si.cb = sizeof si;
    si.dwFlags = STARTF_USESHOWWINDOW; si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi;
    if (!CreateProcessW(NULL, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW | prio, NULL, NULL, &si, &pi)) return;
    CloseHandle(pi.hThread);
    if (outProc) { *outProc = pi.hProcess; return; }
    if (waitMs) WaitForSingleObject(pi.hProcess, waitMs);
    CloseHandle(pi.hProcess);
}
/* like RunHidden, but waits and reports the real exit code (DWORD)-1 if it never launched or never finished in time) */
static DWORD RunHiddenWait(const wchar_t *cmdIn, DWORD prio, DWORD waitMs) {
    wchar_t cmd[1024]; wcsncpy(cmd, cmdIn, 1023); cmd[1023] = 0;
    STARTUPINFOW si; memset(&si, 0, sizeof si); si.cb = sizeof si;
    si.dwFlags = STARTF_USESHOWWINDOW; si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi;
    if (!CreateProcessW(NULL, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW | prio, NULL, NULL, &si, &pi)) return (DWORD)-1;
    CloseHandle(pi.hThread);
    DWORD code = (DWORD)-1;
    DWORD wr = WaitForSingleObject(pi.hProcess, waitMs);
    if (wr == WAIT_OBJECT_0) GetExitCodeProcess(pi.hProcess, &code);
    else if (wr == WAIT_TIMEOUT) { TerminateProcess(pi.hProcess, 1); WaitForSingleObject(pi.hProcess, 5000); }
    CloseHandle(pi.hProcess);
    return code;
}

/* ---------- hardware detection ---------- */
typedef struct { DWORD PropertyId; DWORD QueryType; BYTE Extra[1]; } ARAS_SPQ;
typedef struct { DWORD Version; DWORD Size; BOOLEAN Incurs; } ARAS_SPD;

static int DriveIsHdd(wchar_t letter) { /* 1 = HDD, 0 = SSD, -1 = unknown */
    wchar_t p[16];
    swprintf(p, 16, L"\\\\.\\%lc:", letter);
    HANDLE h = CreateFileW(p, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) return -1;
    ARAS_SPQ q; memset(&q, 0, sizeof q); q.PropertyId = 7; q.QueryType = 0;
    ARAS_SPD d; memset(&d, 0, sizeof d);
    DWORD ret = 0;
    BOOL ok = DeviceIoControl(h, 0x002D1400, &q, sizeof q, &d, sizeof d, &ret, NULL);
    CloseHandle(h);
    if (!ok || ret < sizeof d) return -1;
    return d.Incurs ? 1 : 0;
}

static int PathIsOnHdd(const wchar_t *path) {
    if (path[0] && path[1] == L':') {
        wchar_t root[4] = { path[0], L':', L'\\', 0 };
        UINT t = GetDriveTypeW(root);
        if (t != DRIVE_FIXED && t != DRIVE_REMOVABLE) return 0;
        int r = DriveIsHdd((wchar_t)towupper(path[0]));
        return r < 0 ? 1 : r; /* unknown => assume HDD (the safe, gentle option) */
    }
    return 0;
}

typedef LONG (NTAPI *RtlGetVersion_t)(OSVERSIONINFOW *);

static void DetectHardware(void) {
    HKEY k;
    DWORD sz, type;
    wcscpy(g_cpu, L"CPU");
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", 0, KEY_READ, &k) == 0) {
        sz = sizeof g_cpu;
        RegQueryValueExW(k, L"ProcessorNameString", 0, &type, (BYTE *)g_cpu, &sz);
        RegCloseKey(k);
    }
    { wchar_t *s = g_cpu; while (*s == L' ') s++;
      if (s != g_cpu) memmove(g_cpu, s, (wcslen(s) + 1) * 2); }
    SYSTEM_INFO si; GetSystemInfo(&si); g_cores = (int)si.dwNumberOfProcessors;
    MEMORYSTATUSEX ms; ms.dwLength = sizeof ms; GlobalMemoryStatusEx(&ms);
    g_ramMB = ms.ullTotalPhys / (1024 * 1024);

    SYSTEM_POWER_STATUS ps;
    if (GetSystemPowerStatus(&ps)) g_laptop = (ps.BatteryFlag != 128 && ps.BatteryFlag != 255);
    RtlGetVersion_t rv = (RtlGetVersion_t)GetProcAddress(GetModuleHandleW(L"ntdll"), "RtlGetVersion");
    if (rv) { OSVERSIONINFOW vi; memset(&vi, 0, sizeof vi); vi.dwOSVersionInfoSize = sizeof vi; if (rv(&vi) == 0) g_build = vi.dwBuildNumber; }

    for (int i = 0; i < 32 && g_ngpu < 8; i++) {
        wchar_t path[256];
        swprintf(path, 256, L"SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}\\%04d", i);
        if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, path, 0, KEY_READ, &k) != 0) continue;
        wchar_t name[128]; sz = sizeof name; name[0] = 0;
        if (RegQueryValueExW(k, L"DriverDesc", 0, &type, (BYTE *)name, &sz) == 0 && type == REG_SZ && name[0]) {
            if (!wcsstr(name, L"Basic") && !wcsstr(name, L"Remote") && !wcsstr(name, L"Virtual") &&
                !wcsstr(name, L"Mirage") && !wcsstr(name, L"Parsec") && !wcsstr(name, L"Citrix")) {
                DWORD64 q = 0; sz = 8;
                if (RegQueryValueExW(k, L"HardwareInformation.qwMemorySize", 0, &type, (BYTE *)&q, &sz) != 0) {
                    DWORD d = 0; sz = 4;
                    if (RegQueryValueExW(k, L"HardwareInformation.MemorySize", 0, &type, (BYTE *)&d, &sz) == 0) q = d;
                }
                GPU *g = &g_gpu[g_ngpu];
                wcsncpy(g->name, name, 127); g->name[127] = 0;
                g->vramMB = q / (1024 * 1024); g->keyIdx = i;
                int intel = wcsstr(name, L"Intel") != NULL;
                size_t L = wcslen(name);
                int amdIgp = (wcsstr(name, L"Radeon") || wcsstr(name, L"AMD")) && !wcsstr(name, L" RX ") &&
                             (wcsstr(name, L"Vega") || (L >= 8 && wcscmp(name + L - 8, L"Graphics") == 0)) && g->vramMB <= 2048;
                int arcDesktop = intel && wcsstr(name, L"Arc") && (wcsstr(name, L" A3") || wcsstr(name, L" A5") || wcsstr(name, L" A7") || wcsstr(name, L" B5"));
                g->integrated = (intel && !arcDesktop) || amdIgp;
                g_ngpu++;
            }
        }
        RegCloseKey(k);
    }
    g_best = -1;
    DWORD64 bestScore = 0;
    for (int i = 0; i < g_ngpu; i++) {
        DWORD64 sc = g_gpu[i].vramMB + (g_gpu[i].integrated ? 0 : 1000000) + (wcsstr(g_gpu[i].name, L"NVIDIA") ? 1 : 0);
        if (g_best < 0 || sc > bestScore) { bestScore = sc; g_best = i; }
    }
    wchar_t win[MAX_PATH]; GetWindowsDirectoryW(win, MAX_PATH);
    g_sysDrive = (wchar_t)towupper(win[0]);
    g_sysHdd = PathIsOnHdd(win);

    int dgpu = (g_best >= 0 && !g_gpu[g_best].integrated);
    DWORD64 vram = g_best >= 0 ? g_gpu[g_best].vramMB : 0;
    if (g_ramMB < 3800 || g_cores <= 2 || (!dgpu && g_ramMB < 7000)) g_tier = 0;
    else if (dgpu && vram >= 3800 && g_ramMB >= 11000 && g_cores >= 6) g_tier = 2;
    else g_tier = 1;
}

/* ---------- NT helpers ---------- */
typedef LONG (NTAPI *NtSetInfoProc_t)(HANDLE, ULONG, PVOID, ULONG);
typedef LONG (NTAPI *NtQTR_t)(PULONG, PULONG, PULONG);
typedef LONG (NTAPI *NtSTR_t)(ULONG, BOOLEAN, PULONG);
typedef BOOL (WINAPI *SetProcInfo_t)(HANDLE, int, LPVOID, DWORD);
static NtSetInfoProc_t pNtSetInfo;
static NtQTR_t pNtQTR;
static NtSTR_t pNtSTR;
static SetProcInfo_t pSetProcInfo;

static void EnablePriv(const wchar_t *name) {
    HANDLE t;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &t)) return;
    TOKEN_PRIVILEGES tp; tp.PrivilegeCount = 1; tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
    if (LookupPrivilegeValueW(NULL, name, &tp.Privileges[0].Luid)) AdjustTokenPrivileges(t, FALSE, &tp, 0, NULL, NULL);
    CloseHandle(t);
}
static void SetIoPrio(HANDLE h, ULONG v) { if (pNtSetInfo) pNtSetInfo(h, 33, &v, 4); }
static void SetMemPrio(HANDLE h, ULONG v) { if (pNtSetInfo) pNtSetInfo(h, 39, &v, 4); }

/* ---------- boost state ---------- */
typedef struct { DWORD pid; DWORD cls; } LowE;
static struct {
    int active;
    DWORD pid;
    HANDLE h;
    HWND hwnd;
    wchar_t exe[MAX_PATH];
    wchar_t root[MAX_PATH];
    wchar_t name[80];
    int hdd, score, launcherLike;
    DWORD startTick;
    /* power */
    int schemeSaved, boostMade, protect, dxvk, dxvk64; wchar_t protectName[64];
    int dmSaved; DEVMODEW savedDM; wchar_t monDevice[32];
    int toastSaved; DWORD toastOrig;
    GUID oldScheme, boostScheme;
    int svc[3];
    LowE low[256];
    int nlow;
    int timerSet; ULONG timerOld;
    HANDLE pm, pmThread, preThread, govThread;
    volatile LONG stopPre, stopGov, netSeen, minCap;
} B;

static volatile LONG g_fps = 0, g_fpsAvg = 0, g_fpsOn = 0;
static volatile DWORD g_fpsLast = 0;

/* ---------- power plan: duplicate current plan, tweak it, restore afterwards ---------- */
static const GUID G_HIGH = { 0x8c5e7fda, 0xe8bf, 0x4a96, { 0x9a, 0x85, 0xa6, 0xe2, 0x3a, 0x8c, 0x63, 0x5c } };
static const GUID G_SUB_PROC = { 0x54533251, 0x82be, 0x4824, { 0x96, 0xc1, 0x47, 0xb6, 0x0b, 0x74, 0x0d, 0x00 } };
static const GUID G_PMAX = { 0xbc5038f7, 0x23e0, 0x4960, { 0x96, 0xda, 0x33, 0xab, 0xaf, 0x59, 0x35, 0xec } };
static const GUID G_PMIN = { 0x893dee8e, 0x2bef, 0x41e0, { 0x89, 0xc6, 0xb5, 0x5d, 0x09, 0x29, 0x96, 0x4c } };
static const GUID G_CPMIN = { 0x0cc5b647, 0xc1df, 0x4637, { 0x89, 0x1a, 0xde, 0xc3, 0x5c, 0x31, 0x85, 0x83 } };
static const GUID G_CPMAX = { 0xea062031, 0x0e34, 0x4ff1, { 0x9b, 0x6d, 0xeb, 0x10, 0x59, 0x33, 0x40, 0x28 } };
static const GUID G_BOOSTMODE = { 0xbe337238, 0x0d82, 0x4146, { 0xa9, 0x60, 0x4f, 0x37, 0x49, 0xd4, 0x70, 0xc7 } };
static const GUID G_EPP = { 0x36687f9e, 0xe3a5, 0x4dbf, { 0xb1, 0xdc, 0x15, 0xeb, 0x38, 0x1c, 0x68, 0x63 } };

typedef DWORD (WINAPI *PGetActive)(HKEY, GUID **);
typedef DWORD (WINAPI *PSetActive)(HKEY, const GUID *);
typedef DWORD (WINAPI *PDup)(HKEY, const GUID *, GUID **);
typedef DWORD (WINAPI *PDel)(HKEY, const GUID *);
typedef DWORD (WINAPI *PWrite)(HKEY, const GUID *, const GUID *, const GUID *, DWORD);
typedef DWORD (WINAPI *PName)(HKEY, const GUID *, const GUID *, const GUID *, UCHAR *, DWORD);
static struct { HMODULE m; PGetActive ga; PSetActive sa; PDup dup; PDel del; PWrite wac, wdc; PName nm; } PW;

static void PowerInit(void) {
    if (PW.m) return;
    PW.m = LoadLibraryW(L"powrprof.dll");
    if (!PW.m) return;
    PW.ga = (PGetActive)GetProcAddress(PW.m, "PowerGetActiveScheme");
    PW.sa = (PSetActive)GetProcAddress(PW.m, "PowerSetActiveScheme");
    PW.dup = (PDup)GetProcAddress(PW.m, "PowerDuplicateScheme");
    PW.del = (PDel)GetProcAddress(PW.m, "PowerDeleteScheme");
    PW.wac = (PWrite)GetProcAddress(PW.m, "PowerWriteACValueIndex");
    PW.wdc = (PWrite)GetProcAddress(PW.m, "PowerWriteDCValueIndex");
    PW.nm = (PName)GetProcAddress(PW.m, "PowerWriteFriendlyName");
}
static void PowerSet(const GUID *setting, DWORD v) {
    if (!B.boostMade || !PW.wac) return;
    PW.wac(NULL, &B.boostScheme, &G_SUB_PROC, setting, v);
    if (PW.wdc) PW.wdc(NULL, &B.boostScheme, &G_SUB_PROC, setting, v);
}
static void GuidToStr(const GUID *g, wchar_t *o) { StringFromGUID2(g, o, 64); }

static void PowerBoostOn(void) {
    PowerInit();
    if (!PW.ga || !PW.sa) return;
    GUID *cur = NULL;
    if (PW.ga(NULL, &cur) != 0 || !cur) return;
    B.oldScheme = *cur; LocalFree(cur);
    GUID *nw = NULL;
    if (PW.dup && PW.wac && PW.dup(NULL, &B.oldScheme, &nw) == 0 && nw) {
        B.boostScheme = *nw; LocalFree(nw); B.boostMade = 1;
        if (PW.nm) PW.nm(NULL, &B.boostScheme, NULL, NULL, (UCHAR *)L"Aras Boost", 22);
        PowerSet(&G_CPMIN, 100);                     /* wake every core (no core parking) */
        PowerSet(&G_CPMAX, 100);
        PowerSet(&G_PMIN, g_laptop ? 40 : 85);       /* keep clocks up while gaming */
        PowerSet(&G_PMAX, 100);
        PowerSet(&G_BOOSTMODE, 2);                   /* aggressive turbo */
        PowerSet(&G_EPP, g_laptop ? 25 : 0);         /* performance-leaning (Win10+, ignored elsewhere) */
        if (PW.sa(NULL, &B.boostScheme) == 0) B.schemeSaved = 1;
    } else if (memcmp(&B.oldScheme, &G_HIGH, sizeof(GUID)) != 0 && PW.sa(NULL, &G_HIGH) == 0) {
        B.schemeSaved = 1;
    }
    if (B.schemeSaved) { /* crash recovery: remember how to go back */
        wchar_t a[64], b[64] = L"";
        GuidToStr(&B.oldScheme, a);
        if (B.boostMade) GuidToStr(&B.boostScheme, b);
        RegSetStr(HKEY_CURRENT_USER, REG_APP L"\\Power", L"Restore", a);
        RegSetStr(HKEY_CURRENT_USER, REG_APP L"\\Power", L"Boost", b);
    }
}
static void PowerBoostOff(void) {
    PowerInit();
    if (B.schemeSaved && PW.sa) PW.sa(NULL, &B.oldScheme);
    if (B.boostMade && PW.del) PW.del(NULL, &B.boostScheme);
    B.schemeSaved = 0; B.boostMade = 0;
    RegDelValue(HKEY_CURRENT_USER, REG_APP L"\\Power", L"Restore");
    RegDelValue(HKEY_CURRENT_USER, REG_APP L"\\Power", L"Boost");
}
static void PowerCrashRecover(void) { /* previous run died while boosting */
    wchar_t a[64], b[64];
    if (!RegGetStr(HKEY_CURRENT_USER, REG_APP L"\\Power", L"Restore", a, 64)) return;
    PowerInit();
    GUID old, bs;
    if (PW.sa && CLSIDFromString(a, &old) == 0) PW.sa(NULL, &old);
    if (RegGetStr(HKEY_CURRENT_USER, REG_APP L"\\Power", L"Boost", b, 64) && b[0] && PW.del && CLSIDFromString(b, &bs) == 0)
        PW.del(NULL, &bs);
    RegDelValue(HKEY_CURRENT_USER, REG_APP L"\\Power", L"Restore");
    RegDelValue(HKEY_CURRENT_USER, REG_APP L"\\Power", L"Boost");
}

/* ---------- monitor refresh rate: switch the game's monitor to its highest mode at the current resolution ---------- */
static void RefreshRateOn(HWND gameHwnd) {
    HMONITOR hm = MonitorFromWindow(gameHwnd, MONITOR_DEFAULTTONEAREST);
    MONITORINFOEXW mi; mi.cbSize = sizeof mi;
    if (!GetMonitorInfoW(hm, (MONITORINFO *)&mi)) return;
    wcsncpy(B.monDevice, mi.szDevice, 31);
    DEVMODEW cur; memset(&cur, 0, sizeof cur); cur.dmSize = sizeof cur;
    if (!EnumDisplaySettingsW(mi.szDevice, ENUM_CURRENT_SETTINGS, &cur)) return;
    DEVMODEW best = cur; int bestHz = cur.dmDisplayFrequency;
    for (int i = 0; ; i++) {
        DEVMODEW dm; memset(&dm, 0, sizeof dm); dm.dmSize = sizeof dm;
        if (!EnumDisplaySettingsW(mi.szDevice, i, &dm)) break;
        if (dm.dmPelsWidth == cur.dmPelsWidth && dm.dmPelsHeight == cur.dmPelsHeight && dm.dmBitsPerPel == cur.dmBitsPerPel &&
            dm.dmDisplayFrequency > bestHz) { bestHz = dm.dmDisplayFrequency; best = dm; }
    }
    { RECT w; GetWindowRect(gameHwnd, &w);
      if (w.right - w.left >= mi.rcMonitor.right - mi.rcMonitor.left && w.bottom - w.top >= mi.rcMonitor.bottom - mi.rcMonitor.top) return; }
    B.savedDM = cur;
    if (bestHz > cur.dmDisplayFrequency && bestHz > 1) {
        best.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT | DM_BITSPERPEL | DM_DISPLAYFREQUENCY;
        if (ChangeDisplaySettingsExW(mi.szDevice, &best, NULL, 0, NULL) == DISP_CHANGE_SUCCESSFUL) {
            B.dmSaved = 1; LogNN(L_REFRESH, bestHz, cur.dmDisplayFrequency);
        }
    }
}
static void RefreshRateOff(void) {
    if (!B.dmSaved) return;
    if (B.savedDM.dmDisplayFrequency > 0) ChangeDisplaySettingsExW(B.monDevice, &B.savedDM, NULL, 0, NULL);
    B.dmSaved = 0;
}

/* ---------- silence Windows toast notifications while a game is in front ---------- */
#define NOTIFY_KEY L"Software\\Microsoft\\Windows\\CurrentVersion\\PushNotifications"
#define RECOV REG_APP L"\\Recover"
static void NotifyOff(void) {
    B.toastOrig = RegGetDword(HKEY_CURRENT_USER, NOTIFY_KEY, L"ToastEnabled", 1);
    B.toastSaved = 1;
    RegSetDword(HKEY_CURRENT_USER, RECOV, L"Toast", B.toastOrig + 1);
    RegSetDword(HKEY_CURRENT_USER, NOTIFY_KEY, L"ToastEnabled", 0);
}
static void NotifyOn(void) {
    if (!B.toastSaved) return;
    RegSetDword(HKEY_CURRENT_USER, NOTIFY_KEY, L"ToastEnabled", B.toastOrig);
    B.toastSaved = 0;
    RegDelValue(HKEY_CURRENT_USER, RECOV, L"Toast");
}

/* ---------- timer resolution + per-process power throttling ---------- */
static void TimerOn(void) {
    if (!pNtQTR || !pNtSTR) { timeBeginPeriod(1); B.timerSet = 1; return; }
    ULONG mn = 0, mx = 0, cur = 0;
    if (pNtQTR(&mn, &mx, &cur) == 0 && mx) {
        ULONG want = mx; /* mx is the finest resolution the system allows (e.g. 5000 = 0.5 ms) */
        if (cur > want && pNtSTR(want, TRUE, &cur) == 0) { B.timerSet = 2; B.timerOld = want; return; }
    }
    timeBeginPeriod(1); B.timerSet = 1;
}
static void TimerOff(void) {
    if (B.timerSet == 2 && pNtSTR) { ULONG c; pNtSTR(B.timerOld, FALSE, &c); }
    else if (B.timerSet == 1) timeEndPeriod(1);
    B.timerSet = 0;
}
typedef struct { ULONG Version; ULONG ControlMask; ULONG StateMask; } ARAS_PPT;
static void TuneGameProcess(HANDLE h) {
    SetPriorityClass(h, HIGH_PRIORITY_CLASS);
    SetIoPrio(h, 3);
    SetMemPrio(h, 5);
    SetProcessPriorityBoost(h, FALSE);
    DWORD_PTR pm = 0, sm = 0;
    if (GetProcessAffinityMask(h, &pm, &sm) && pm != sm) SetProcessAffinityMask(h, sm); /* all cores allowed */
    if (pSetProcInfo) { /* Win10/11: never throttle the game, honour its own timer requests */
        ARAS_PPT t; t.Version = 1; t.ControlMask = 0x1 | 0x4; t.StateMask = 0;
        pSetProcInfo(h, 4, &t, sizeof t);
    }
}

/* ---------- process lists ---------- */
static const wchar_t *PROT[] = {
    L"system", L"registry", L"smss.exe", L"csrss.exe", L"wininit.exe", L"winlogon.exe", L"services.exe", L"lsass.exe",
    L"svchost.exe", L"dwm.exe", L"explorer.exe", L"audiodg.exe", L"ctfmon.exe", L"sihost.exe", L"fontdrvhost.exe",
    L"msmpeng.exe", L"nvcontainer.exe", L"nvdisplay.container.exe", L"radeonsoftware.exe", L"amdrsserv.exe",
    L"discord.exe", L"teamspeak3.exe", L"ts3client_win64.exe", L"steam.exe", L"steamwebhelper.exe", L"obs64.exe", L"obs32.exe",
    L"easyanticheat.exe", L"easyanticheat_eos.exe", L"beservice.exe", L"vgc.exe", L"vgtray.exe", L"faceit.exe",
    L"arasgamebooster.exe", L"arasbooster.exe", NULL
};
static int InListI(const wchar_t **l, const wchar_t *n) {
    for (int i = 0; l[i]; i++) if (_wcsicmp(l[i], n) == 0) return 1;
    return 0;
}
static const wchar_t *LOWLIST[] = {
    L"onedrive.exe", L"googledrivefs.exe", L"dropbox.exe", L"microsoftedgeupdate.exe", L"googleupdate.exe",
    L"searchindexer.exe", L"searchprotocolhost.exe", L"searchfilterhost.exe", L"teams.exe", L"ms-teams.exe",
    L"skype.exe", L"adobeupdateservice.exe", L"adobearm.exe", L"jusched.exe", L"compattelrunner.exe",
    L"musnotification.exe", L"tiworker.exe", L"mpcmdrun.exe", L"onedrivestandaloneupdater.exe",
    L"officeclicktorun.exe", L"msiexec.exe", L"backgroundtaskhost.exe", NULL
};

/* ---------- learned background offenders: apps that were actually heavy during past gaming sessions on THIS PC,
 * instead of only the fixed LOWLIST. Learned from CpuHogScan()'s own real-time detection, persisted across runs. */
#define BGLEARN_KEY REG_APP L"\\BgLearn"
#define BGLEARN_THRESHOLD 3
static wchar_t g_learnedBg[160][64]; static int g_nLearnedBg = 0;
static void LoadLearnedBg(void) {
    g_nLearnedBg = 0;
    HKEY k;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, BGLEARN_KEY, 0, KEY_READ, &k) != 0) return;
    for (DWORD i = 0; i < 160; i++) {
        wchar_t nm[64]; DWORD nl = 64, val = 0, vs = 4, type = 0;
        if (RegEnumValueW(k, i, nm, &nl, NULL, &type, (BYTE *)&val, &vs) != 0) break;
        if (type == REG_DWORD && val >= BGLEARN_THRESHOLD && g_nLearnedBg < 160) wcscpy(g_learnedBg[g_nLearnedBg++], nm);
    }
    RegCloseKey(k);
}
static int InLearnedBg(const wchar_t *exeName) {
    for (int i = 0; i < g_nLearnedBg; i++) if (!_wcsicmp(g_learnedBg[i], exeName)) return 1;
    return 0;
}
static void LearnHeavy(const wchar_t *exeName) {
    HKEY k;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, BGLEARN_KEY, 0, NULL, 0, KEY_READ | KEY_SET_VALUE, NULL, &k, NULL) != 0) return;
    DWORD val = 0, vs = 4, type = 0;
    if (RegQueryValueExW(k, exeName, 0, &type, (BYTE *)&val, &vs) != 0 || type != REG_DWORD) val = 0;
    if (val < 1000) { val++; RegSetValueExW(k, exeName, 0, REG_DWORD, (BYTE *)&val, 4); }
    RegCloseKey(k);
}

static void AddLow(DWORD pid, HANDLE h, DWORD newcls) {
    if (B.nlow >= 256) return;
    for (int i = 0; i < B.nlow; i++) if (B.low[i].pid == pid) return;
    DWORD old = GetPriorityClass(h);
    if (!old || old == IDLE_PRIORITY_CLASS) return;
    if (SetPriorityClass(h, newcls)) {
        B.low[B.nlow].pid = pid; B.low[B.nlow].cls = old; B.nlow++;
        if (newcls == IDLE_PRIORITY_CLASS) { SetIoPrio(h, 0); SetMemPrio(h, 1); }
    }
}
static int g_nLearnedLowered = 0;
static void LowerBackground(void) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return;
    PROCESSENTRY32W pe; pe.dwSize = sizeof pe;
    B.nlow = 0; g_nLearnedLowered = 0;
    LoadLearnedBg();
    if (Process32FirstW(snap, &pe)) do {
        if (pe.th32ProcessID == B.pid) continue;
        int fixed = InListI(LOWLIST, pe.szExeFile), learned = !fixed && InLearnedBg(pe.szExeFile);
        if (!fixed && !learned) continue;
        HANDLE h = OpenProcess(PROCESS_SET_INFORMATION | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pe.th32ProcessID);
        if (h) {
            int before = B.nlow;
            AddLow(pe.th32ProcessID, h, fixed ? IDLE_PRIORITY_CLASS : BELOW_NORMAL_PRIORITY_CLASS);
            if (learned && B.nlow > before) g_nLearnedLowered++;
            CloseHandle(h);
        }
    } while (Process32NextW(snap, &pe));
    CloseHandle(snap);
}
static void RestoreBackground(void) {
    for (int i = 0; i < B.nlow; i++) {
        HANDLE h = OpenProcess(PROCESS_SET_INFORMATION | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, B.low[i].pid);
        if (h) {
            DWORD c = GetPriorityClass(h);
            if (c == IDLE_PRIORITY_CLASS || c == BELOW_NORMAL_PRIORITY_CLASS) {
                SetPriorityClass(h, B.low[i].cls); SetIoPrio(h, 2); SetMemPrio(h, 5);
            }
            CloseHandle(h);
        }
    }
    B.nlow = 0;
}

static int InGameDir(HANDLE h) {
    wchar_t p[MAX_PATH]; DWORD n = MAX_PATH;
    if (!B.root[0] || !QueryFullProcessImageNameW(h, 0, p, &n)) return 0;
    return _wcsnicmp(p, B.root, wcslen(B.root)) == 0;
}
static DWORD FgPid(void) {
    DWORD pid = 0; HWND f = GetForegroundWindow();
    if (f) GetWindowThreadProcessId(f, &pid);
    return pid;
}

/* free RAM: shrink the working set of big background apps (they page back in only when used) */
static int TrimBackground(void) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe; pe.dwSize = sizeof pe;
    DWORD mySid = 0, fg = FgPid(), me = GetCurrentProcessId(); int n = 0;
    ProcessIdToSessionId(me, &mySid);
    if (Process32FirstW(snap, &pe)) do {
        DWORD sid = 0;
        if (pe.th32ProcessID <= 4 || pe.th32ProcessID == B.pid || pe.th32ProcessID == me || pe.th32ProcessID == fg) continue;
        if (InListI(PROT, pe.szExeFile)) continue;
        if (!ProcessIdToSessionId(pe.th32ProcessID, &sid) || sid != mySid) continue;
        HANDLE h = OpenProcess(PROCESS_SET_QUOTA | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pe.th32ProcessID);
        if (!h) continue;
        PROCESS_MEMORY_COUNTERS pmc;
        if (!InGameDir(h) && GetProcessMemoryInfo(h, &pmc, sizeof pmc) && pmc.WorkingSetSize >= 100u * 1024 * 1024) {
            if (SetProcessWorkingSetSize(h, (SIZE_T)-1, (SIZE_T)-1)) n++;
        }
        CloseHandle(h);
    } while (Process32NextW(snap, &pe));
    CloseHandle(snap);
    return n;
}

/* heavy background CPU users get BELOW_NORMAL while the game runs */
static struct { DWORD pid; ULONGLONG t; } g_cpuPrev[512];
static int g_ncpuPrev = 0;
static ULONGLONG g_cpuWall = 0;
static void CpuHogScan(void) {
    FILETIME ft; GetSystemTimeAsFileTime(&ft);
    ULONGLONG wall = ((ULONGLONG)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
    ULONGLONG dWall = wall - g_cpuWall;
    int first = (g_cpuWall == 0 || dWall < 10000000ULL);
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return;
    DWORD fg = FgPid(), me = GetCurrentProcessId(), mySid = 0; ProcessIdToSessionId(me, &mySid);
    struct { DWORD pid; ULONGLONG t; } cur[512]; int nc = 0;
    PROCESSENTRY32W pe; pe.dwSize = sizeof pe;
    if (Process32FirstW(snap, &pe)) do {
        DWORD pid = pe.th32ProcessID, sid = 0;
        if (pid <= 4 || pid == B.pid || pid == me || nc >= 512) continue;
        HANDLE h = OpenProcess(PROCESS_SET_INFORMATION | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
        if (!h) continue;
        FILETIME c, e, k, u;
        if (GetProcessTimes(h, &c, &e, &k, &u)) {
            ULONGLONG t = (((ULONGLONG)k.dwHighDateTime << 32) | k.dwLowDateTime) + (((ULONGLONG)u.dwHighDateTime << 32) | u.dwLowDateTime);
            cur[nc].pid = pid; cur[nc].t = t; nc++;
            if (!first) {
                for (int i = 0; i < g_ncpuPrev; i++) if (g_cpuPrev[i].pid == pid && t >= g_cpuPrev[i].t) {
                    ULONGLONG d = t - g_cpuPrev[i].t;
                    int pct = (int)((d * 100) / (dWall * (ULONGLONG)g_cores));
                    if (pct >= 8 && pid != fg && !InListI(PROT, pe.szExeFile) && ProcessIdToSessionId(pid, &sid) && sid == mySid &&
                        !InGameDir(h) && GetPriorityClass(h) == NORMAL_PRIORITY_CLASS) {
                        AddLow(pid, h, BELOW_NORMAL_PRIORITY_CLASS);
                        LearnHeavy(pe.szExeFile); /* remember: next time a game runs, lower this one from the start */
                    }
                    break;
                }
            }
        }
        CloseHandle(h);
    } while (Process32NextW(snap, &pe));
    CloseHandle(snap);
    memcpy(g_cpuPrev, cur, sizeof(cur[0]) * nc); g_ncpuPrev = nc; g_cpuWall = wall;
}

/* ---------- temperature (ACPI thermal zone via WMI) + thermal governor ---------- */
static IWbemServices *WmiConnect(void) {
    IWbemLocator *loc = NULL; IWbemServices *svc = NULL;
    if (FAILED(CoCreateInstance(&CLSID_WbemLocator, NULL, CLSCTX_INPROC_SERVER, &IID_IWbemLocator, (void **)&loc))) return NULL;
    BSTR ns = SysAllocString(L"ROOT\\WMI");
    HRESULT hr = IWbemLocator_ConnectServer(loc, ns, NULL, NULL, NULL, 0, NULL, NULL, &svc);
    SysFreeString(ns); IWbemLocator_Release(loc);
    if (FAILED(hr)) return NULL;
    CoSetProxyBlanket((IUnknown *)svc, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, NULL, RPC_C_AUTHN_LEVEL_CALL,
                      RPC_C_IMP_LEVEL_IMPERSONATE, NULL, EOAC_NONE);
    return svc;
}
static int WmiTemp(IWbemServices *svc) {
    IEnumWbemClassObject *en = NULL;
    BSTR lang = SysAllocString(L"WQL"), q = SysAllocString(L"SELECT CurrentTemperature FROM MSAcpi_ThermalZoneTemperature");
    HRESULT hr = IWbemServices_ExecQuery(svc, lang, q, WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY, NULL, &en);
    SysFreeString(lang); SysFreeString(q);
    if (FAILED(hr) || !en) return -1;
    int best = -1;
    for (;;) {
        IWbemClassObject *o = NULL; ULONG n = 0;
        if (IEnumWbemClassObject_Next(en, 2000, 1, &o, &n) != S_OK || !n) break;
        VARIANT v; VariantInit(&v);
        if (IWbemClassObject_Get(o, L"CurrentTemperature", 0, &v, NULL, NULL) == S_OK && (v.vt == VT_I4 || v.vt == VT_UI4)) {
            int c = (int)(v.lVal / 10) - 273;
            if (c > 0 && c < 130 && c > best) best = c;
        }
        VariantClear(&v);
        IWbemClassObject_Release(o);
    }
    IEnumWbemClassObject_Release(en);
    return best;
}

static volatile LONG g_gpuTempC = -1;
static int NvTemp(void) { /* NVIDIA driver library, no kernel driver of our own */
    typedef int (*Init_t)(void); typedef int (*Dev_t)(unsigned, void **); typedef int (*Temp_t)(void *, int, unsigned *);
    static int tried; static Temp_t temp; static void *dev;
    if (!tried) {
        tried = 1;
        wchar_t p[MAX_PATH]; GetSystemDirectoryW(p, MAX_PATH - 12); wcscat(p, L"\\nvml.dll");
        HMODULE m = LoadLibraryW(p);
        if (!m && GetEnvironmentVariableW(L"ProgramW6432", p, MAX_PATH - 40)) { wcscat(p, L"\\NVIDIA Corporation\\NVSMI\\nvml.dll"); m = LoadLibraryW(p); }
        if (m) {
            Init_t in = (Init_t)(void *)GetProcAddress(m, "nvmlInit_v2");
            Dev_t gd = (Dev_t)(void *)GetProcAddress(m, "nvmlDeviceGetHandleByIndex_v2");
            if (in && gd && in() == 0 && gd(0, &dev) == 0) temp = (Temp_t)(void *)GetProcAddress(m, "nvmlDeviceGetTemperature");
        }
    }
    unsigned t = 0;
    return temp && temp(dev, 0, &t) == 0 && t > 0 && t < 130 ? (int)t : -1;
}
static int ZoneTemp(void) { /* Windows thermal zone performance counter (Kelvin) */
    static PDH_HQUERY q; static PDH_HCOUNTER c; static int state;
    if (!state) state = PdhOpenQueryW(NULL, 0, &q) == 0 && PdhAddEnglishCounterW(q, L"\\Thermal Zone Information(*)\\Temperature", 0, &c) == 0 ? 1 : -1;
    if (state < 0 || PdhCollectQueryData(q) != 0) return -1;
    static BYTE buf[8192]; DWORD sz = sizeof buf, n = 0; int best = -1;
    PDH_FMT_COUNTERVALUE_ITEM_W *it = (PDH_FMT_COUNTERVALUE_ITEM_W *)buf;
    if (PdhGetFormattedCounterArrayW(c, PDH_FMT_LONG, &sz, &n, it) != 0) return -1;
    for (DWORD i = 0; i < n; i++) { int v = (int)it[i].FmtValue.longValue - 273; if (v > 0 && v < 130 && v > best) best = v; }
    return best;
}
/* a value that never moves while the load swings is a firmware placeholder, not a sensor */
static int LiveTemp(int t, int load) {
    static int last = -1, same, lo = 100, hi, dead;
    if (t <= 0) return -1;
    if (t != last) { last = t; same = 0; lo = 100; hi = 0; dead = 0; return t; }
    if (load < lo) lo = load;
    if (load > hi) hi = load;
    if (++same >= 40 && hi - lo > 35) dead = 1;
    return dead ? -1 : t;
}
static const int CAPS[] = { 100, 99, 90, 80, 70, 60 }; /* 99% = turbo off, the biggest heat saver */
static void SetCap(int pct) {
    if (!B.boostMade || !PW.wac) return;
    int base = g_laptop ? 40 : 85;
    PowerSet(&G_PMIN, pct < base ? pct : base); /* a minimum above the cap would defeat the cap */
    PowerSet(&G_PMAX, pct);
    if (PW.sa) PW.sa(NULL, &B.boostScheme);
}
static void MemCheck(void) {
    static DWORD lastTrim = 0;
    MEMORYSTATUSEX ms; ms.dwLength = sizeof ms; GlobalMemoryStatusEx(&ms);
    if ((ms.ullAvailPhys * 100 / ms.ullTotalPhys <= 12 || ms.ullAvailPhys < (1024ULL << 20)) && GetTickCount() - lastTrim > 45000) {
        lastTrim = GetTickCount();
        int n = TrimBackground();
        if (n) LogN(L_LOWRAM, n);
    }
}

static volatile LONG g_tempExact;
typedef struct { unsigned load[256], tj[128], cores, cpus; float temp[256], vid, mhz, fsb, mul; char name[100]; unsigned char fahr, delta; } CTDATA;
static int CoreTempRead(void) {
    HANDLE h = OpenFileMappingW(FILE_MAP_READ, FALSE, L"CoreTempMappingObjectEx");
    if (!h) return -1;
    int best = -1; CTDATA *d = (CTDATA *)MapViewOfFile(h, FILE_MAP_READ, 0, 0, sizeof(CTDATA));
    if (d) {
        unsigned n = d->cores, p = d->cpus ? d->cpus : 1;
        for (unsigned i = 0; p <= 128 && n <= 256 && i < n * p && i < 256; i++) {
            float t = d->temp[i];
            if (d->delta) t = (float)d->tj[i / n] - t;
            else if (d->fahr) t = (t - 32) * 5 / 9;
            if (t > 0 && t < 130 && (int)t > best) best = (int)t;
        }
        UnmapViewOfFile(d);
    }
    CloseHandle(h); return best;
}

#include "sensor.h"
static DWORD WINAPI GovThread(LPVOID u) {
    (void)u;
    CoInitializeEx(NULL, COINIT_MULTITHREADED);
    IWbemServices *svc = WmiConnect();
    int idx = 0, tick = 0;
    FILETIME i0, k0, u0, i1, k1, u1;
    GetSystemTimes(&i0, &k0, &u0);
    #define FT64(f) (((ULONGLONG)(f).dwHighDateTime << 32) | (f).dwLowDateTime)
    while (!B.stopGov) {
        for (int s = 0; s < 12 && !B.stopGov; s++) Sleep(250);
        if (B.stopGov) break;
        tick++;
        GetSystemTimes(&i1, &k1, &u1);
        ULONGLONG di = FT64(i1) - FT64(i0), dt = (FT64(k1) - FT64(k0)) + (FT64(u1) - FT64(u0));
        i0 = i1; k0 = k1; u0 = u1;
        if (dt) g_load = (LONG)(100 - (di * 100) / dt);
        int t = svc ? WmiTemp(svc) : -1;
        if (t <= 0) t = ZoneTemp();
        t = LiveTemp(t, (int)g_load);
        { int ct = PioTemp(); if (ct <= 0) ct = CoreTempRead(); g_tempExact = ct > 0; if (ct > 0) t = ct; }
        g_tempC = t;
        g_gpuTempC = NvTemp();
        if (t <= 0 && g_laptop && g_gpuTempC > 0) t = (int)g_gpuTempC - 3; /* shared cooling; a desktop GPU temperature says nothing about the CPU */
        int want = idx;
        if (t > 0) {
            if (t >= 93) want = idx + 1;
            else if (t >= 88 && idx < 2) want = idx + 1;
            else if (t <= 80) want = idx - 1;
        } else want = 0;   /* no sensor: load is not heat, leave the CPU at full speed */
        if (want < 0) want = 0;
        if (want > 5) want = 5;
        if (!B.boostMade) want = 0; /* no own power plan: cannot cap, so do not report a cap */
        if (want != idx) {
            idx = want; g_capPct = CAPS[idx]; SetCap(CAPS[idx]);
            if (idx == 0) Log(L_THERM_OK); else LogN(L_THERM_HOT, CAPS[idx]);
        }
        if (!B.netSeen && CompanionUsesNetwork(B.pid)) B.netSeen = 1;
        if (g_capPct < B.minCap) B.minCap = g_capPct;
        if (tick % 2 == 0) CpuHogScan();
        if (tick % 5 == 0) MemCheck();
    }
    if (svc) IWbemServices_Release(svc);
    CoUninitialize();
    return 0;
}

static const wchar_t *SVCN[3] = { L"SysMain", L"WSearch", L"wuauserv" };
static void StopServices(void) {
    SC_HANDLE m = OpenSCManagerW(NULL, NULL, SC_MANAGER_CONNECT);
    if (!m) return;
    for (int i = 0; i < 2; i++) {   /* index 2 (wuauserv) is kept only to recover older runs */
        B.svc[i] = 0;
        SC_HANDLE s = OpenServiceW(m, SVCN[i], SERVICE_QUERY_STATUS | SERVICE_STOP | SERVICE_START);
        if (!s) continue;
        SERVICE_STATUS st;
        if (QueryServiceStatus(s, &st) && st.dwCurrentState == SERVICE_RUNNING && (st.dwControlsAccepted & SERVICE_ACCEPT_STOP)) {
            if (ControlService(s, SERVICE_CONTROL_STOP, &st)) { B.svc[i] = 1;
                RegSetDword(HKEY_CURRENT_USER, RECOV, SVCN[i], 1); }
        }
        CloseServiceHandle(s);
    }
    CloseServiceHandle(m);
}
static void RestartServices(void) {
    SC_HANDLE m = OpenSCManagerW(NULL, NULL, SC_MANAGER_CONNECT);
    if (!m) return;
    for (int i = 0; i < 3; i++) {
        if (!B.svc[i]) continue;
        SC_HANDLE s = OpenServiceW(m, SVCN[i], SERVICE_START);
        if (!s) continue;
        if (StartServiceW(s, 0, NULL) || GetLastError() == ERROR_SERVICE_ALREADY_RUNNING) {
            B.svc[i] = 0;
            RegDelValue(HKEY_CURRENT_USER, RECOV, SVCN[i]);
        }
        CloseServiceHandle(s);
    }
    CloseServiceHandle(m);
}

/* =====================================================================
 *  Registry / driver optimizer (every original value is backed up -> fully reversible)
 * ===================================================================== */
#define RBK REG_APP L"\\RegBackup"
#define CLASS_GPU L"SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}"

static HKEY HiveKey(int hive) { return hive == 0 ? HKEY_LOCAL_MACHINE : HKEY_CURRENT_USER; }
static REGSAM WowFlag(int hive) { return hive == 0 ? KEY_WOW64_64KEY : 0; }

/* returns 1 when the value was changed. temp=1 entries are also reverted on every normal exit (used by the VRAM spoofer). */
static volatile LONG g_preBusy, g_busy;
static CRITICAL_SECTION g_csReg;
static int RegApplyRaw(int hive, const wchar_t *path, const wchar_t *name, DWORD type, DWORD dw, ULONGLONG qw, const wchar_t *sz, int temp) {
    HKEY k;
    if (RegCreateKeyExW(HiveKey(hive), path, 0, NULL, 0, KEY_READ | KEY_SET_VALUE | WowFlag(hive), NULL, &k, NULL) != 0) return 0;
    BYTE old[1024], nw[600]; DWORD ot = 0, os = sizeof old, ns = 0;
    LONG q = RegQueryValueExW(k, name, 0, &ot, old, &os);
    if (q == ERROR_MORE_DATA) { RegCloseKey(k); return 0; }   /* cannot back it up: leave it alone */
    int existed = q == 0;
    if (type == REG_DWORD) { memcpy(nw, &dw, 4); ns = 4; }
    else if (type == REG_QWORD) { memcpy(nw, &qw, 8); ns = 8; }
    else { ns = (DWORD)((wcslen(sz) + 1) * 2); if (ns > sizeof nw) ns = sizeof nw; memcpy(nw, sz, ns); }
    if (existed && ot == type && os == ns && memcmp(old, nw, ns) == 0) { RegCloseKey(k); return 0; }
    wchar_t id[400], bk[200];
    swprintf(id, 400, L"%d|%ls|%ls", hive, path, name);
    swprintf(bk, 200, RBK L"\\%08lx", (unsigned long)FnvW(id));
    if (RegGetDword(HKEY_CURRENT_USER, bk, L"Saved", 0) == 0) {
        HKEY h;
        LONG br = RegCreateKeyExW(HKEY_CURRENT_USER, bk, 0, NULL, 0, KEY_SET_VALUE, NULL, &h, NULL);
        if (br == 0) {
            DWORD hv = (DWORD)hive, ex = (DWORD)existed, ty = existed ? ot : type, tp = (DWORD)temp, one = 1;
#define PUT(n, t, d, len) if (br == 0) br = RegSetValueExW(h, n, 0, t, (const BYTE *)(d), (DWORD)(len))
            PUT(L"Hive", REG_DWORD, &hv, 4);
            PUT(L"Path", REG_SZ, path, (wcslen(path) + 1) * 2);
            PUT(L"Name", REG_SZ, name, (wcslen(name) + 1) * 2);
            PUT(L"Existed", REG_DWORD, &ex, 4);
            PUT(L"Type", REG_DWORD, &ty, 4);
            PUT(L"Temp", REG_DWORD, &tp, 4);
            if (existed) { PUT(L"Data", REG_BINARY, old, os); }
            PUT(L"Saved", REG_DWORD, &one, 4);   /* written last: marks the backup complete */
#undef PUT
            RegCloseKey(h);
        }
        if (br != 0) { RegDeleteKeyW(HKEY_CURRENT_USER, bk); RegCloseKey(k); return 0; }
    }
    int ok = RegSetValueExW(k, name, 0, type, nw, ns) == 0;
    RegCloseKey(k);
    return ok;
}
static int RegApply(int hive, const wchar_t *path, const wchar_t *name, DWORD type, DWORD dw, ULONGLONG qw, const wchar_t *sz, int temp) {
    EnterCriticalSection(&g_csReg);
    int r = RegApplyRaw(hive, path, name, type, dw, qw, sz, temp);
    LeaveCriticalSection(&g_csReg); return r;
}
#define RDW(hive, path, name, v, temp) RegApply(hive, path, name, REG_DWORD, v, 0, NULL, temp)

/* which: 0 = everything, 1 = only temp entries (spoofer), 2 = only permanent entries (optimizer) */
static int RegRestoreRaw(int which) {
    HKEY k; static wchar_t names[512][16]; int n = 0, done = 0;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, RBK, 0, KEY_READ, &k) != 0) return 0;
    while (n < 512) { DWORD l = 16; if (RegEnumKeyExW(k, n, names[n], &l, NULL, NULL, NULL, NULL) != 0) break; n++; }
    RegCloseKey(k);
    for (int i = 0; i < n; i++) {
        wchar_t bk[200], path[400], name[200];
        swprintf(bk, 200, RBK L"\\%ls", names[i]);
        int temp = (int)RegGetDword(HKEY_CURRENT_USER, bk, L"Temp", 0);
        if ((which == 1 && !temp) || (which == 2 && temp)) continue;
        int hive = (int)RegGetDword(HKEY_CURRENT_USER, bk, L"Hive", 0);
        int existed = (int)RegGetDword(HKEY_CURRENT_USER, bk, L"Existed", 0);
        DWORD type = RegGetDword(HKEY_CURRENT_USER, bk, L"Type", REG_DWORD);
        BYTE data[1024]; DWORD ds = sizeof data, dt = 0; HKEY b;
        if (!RegGetStr(HKEY_CURRENT_USER, bk, L"Path", path, 400) || !RegGetStr(HKEY_CURRENT_USER, bk, L"Name", name, 200)) continue;   /* damaged record: keep it, never discard */
        if (existed) {
            ds = 0;
            if (RegOpenKeyExW(HKEY_CURRENT_USER, bk, 0, KEY_READ, &b) == 0) { ds = sizeof data; if (RegQueryValueExW(b, L"Data", 0, &dt, data, &ds) != 0) ds = 0; RegCloseKey(b); }
            if (!ds) continue;   /* damaged record: keep it, never discard */
        }
        HKEY t; LONG rr = RegOpenKeyExW(HiveKey(hive), path, 0, KEY_SET_VALUE | WowFlag(hive), &t);
        if (rr == 0) {
            rr = existed ? RegSetValueExW(t, name, 0, type, data, ds) : RegDeleteValueW(t, name);
            RegCloseKey(t);
        }
        if (!existed && rr == ERROR_FILE_NOT_FOUND) rr = 0;   /* already absent */
        if (rr == 0) { RegDeleteKeyW(HKEY_CURRENT_USER, bk); done++; }   /* otherwise retry next time */
    }
    return done;
}

static int RegRestoreAll(int which) {
    EnterCriticalSection(&g_csReg);
    int r = 0, n;
    do { n = RegRestoreRaw(which); r += n; } while (n > 0);   /* more than 512 records: go again */
    LeaveCriticalSection(&g_csReg); return r;
}
static int GpuVendor(void) { /* 1 = NVIDIA, 2 = AMD, 0 = other */
    if (g_best < 0) return 0;
    const wchar_t *n = g_gpu[g_best].name;
    if (wcsstr(n, L"NVIDIA") || wcsstr(n, L"GeForce")) return 1;
    if (wcsstr(n, L"AMD") || wcsstr(n, L"Radeon")) return 2;
    return 0;
}
static void GpuClassPath(wchar_t *out) { swprintf(out, 300, CLASS_GPU L"\\%04d", g_gpu[g_best].keyIdx); }

/* "Scaling" in the display configuration: 3 = stretch to the full screen, so a game running at a lower
 * resolution fills the whole monitor instead of showing black borders / a small picture */
static int ScalingFix(void) {
    HKEY k; int n = 0, outputs = 0;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet\\Control\\GraphicsDrivers\\Configuration", 0, KEY_READ | KEY_WOW64_64KEY, &k) != 0) return 0;
    for (DWORD i = 0; i < 64; i++) {
        wchar_t c[200]; DWORD cl = 200;
        if (RegEnumKeyExW(k, i, c, &cl, NULL, NULL, NULL, NULL) != 0) break;
        wchar_t p1[500]; swprintf(p1, 500, L"SYSTEM\\CurrentControlSet\\Control\\GraphicsDrivers\\Configuration\\%ls", c);
        HKEY k1; if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, p1, 0, KEY_READ | KEY_WOW64_64KEY, &k1) != 0) continue;
        for (DWORD j = 0; j < 16; j++) {
            wchar_t s[64]; DWORD sl = 64;
            if (RegEnumKeyExW(k1, j, s, &sl, NULL, NULL, NULL, NULL) != 0) break;
            wchar_t p2[560]; swprintf(p2, 560, L"%ls\\%ls", p1, s);
            HKEY k2; if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, p2, 0, KEY_READ | KEY_WOW64_64KEY, &k2) != 0) continue;
            for (DWORD m = 0; m < 16; m++) {
                wchar_t u[64]; DWORD ul = 64;
                if (RegEnumKeyExW(k2, m, u, &ul, NULL, NULL, NULL, NULL) != 0) break;
                wchar_t p3[640]; swprintf(p3, 640, L"%ls\\%ls", p2, u);
                HKEY k3; DWORD t = 0, v = 0, vs = 4;
                if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, p3, 0, KEY_READ | KEY_WOW64_64KEY, &k3) != 0) continue;
                int has = RegQueryValueExW(k3, L"Scaling", 0, &t, (BYTE *)&v, &vs) == 0 && t == REG_DWORD;
                RegCloseKey(k3);
                if (has) { outputs++; if (RDW(0, p3, L"Scaling", 3, 0)) n++; }
            }
            RegCloseKey(k2);
        }
        RegCloseKey(k1);
    }
    RegCloseKey(k);
    if (n) LogN(L_SCALING, outputs);
    return n;
}

static int RegOptApply(void) {
    int n = 0, drv = 0;
    const wchar_t *sp = L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Multimedia\\SystemProfile";
    const wchar_t *gm = L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Multimedia\\SystemProfile\\Tasks\\Games";
    n += RDW(0, sp, L"SystemResponsiveness", 0, 0);
    n += RDW(0, sp, L"NetworkThrottlingIndex", 0xFFFFFFFF, 0);
    n += RDW(0, gm, L"GPU Priority", 8, 0);
    n += RDW(0, gm, L"Priority", 6, 0);
    n += RegApply(0, gm, L"Scheduling Category", REG_SZ, 0, 0, L"High", 0);
    n += RegApply(0, gm, L"SFIO Priority", REG_SZ, 0, 0, L"High", 0);
    n += RDW(0, L"SYSTEM\\CurrentControlSet\\Control\\PriorityControl", L"Win32PrioritySeparation", 0x26, 0);
    if (!g_laptop) n += RDW(0, L"SYSTEM\\CurrentControlSet\\Control\\Power\\PowerThrottling", L"PowerThrottlingOff", 1, 0);
    if (g_tier < 2) { /* slow GPUs: give the driver more time before Windows declares "driver stopped responding" */
        n += RDW(0, L"SYSTEM\\CurrentControlSet\\Control\\GraphicsDrivers", L"TdrDelay", 8, 0);
        n += RDW(0, L"SYSTEM\\CurrentControlSet\\Control\\GraphicsDrivers", L"TdrDdiDelay", 10, 0);
    }
    if (g_build >= 19041) { /* HAGS: official, Microsoft-documented since Windows 10 2004; needs a restart to take effect */
        if (RDW(0, L"SYSTEM\\CurrentControlSet\\Control\\GraphicsDrivers", L"HwSchMode", 2, 0)) Log(L_HAGS);
    }
    n += RDW(1, L"System\\GameConfigStore", L"GameDVR_Enabled", 0, 0);
    n += RDW(1, L"Software\\Microsoft\\Windows\\CurrentVersion\\GameDVR", L"AppCaptureEnabled", 0, 0);
    n += RDW(1, L"Software\\Microsoft\\GameBar", L"AutoGameModeEnabled", 1, 0);
    n += RDW(1, L"Software\\Microsoft\\GameBar", L"AllowAutoGameMode", 1, 0);
    if (g_best >= 0 && !g_gpu[g_best].integrated) {
        if (g_laptop) Log(L_LAPTOP_SKIP);
        else {
            wchar_t p[300]; GpuClassPath(p);
            int v = GpuVendor();
            if (v == 1) {
                drv += RDW(0, p, L"PowerMizerEnable", 1, 0);
                drv += RDW(0, p, L"PowerMizerLevel", 1, 0);
                drv += RDW(0, p, L"PowerMizerLevelAC", 1, 0);
                drv += RDW(0, p, L"PerfLevelSrc", 0x2222, 0);
            } else if (v == 2) {
                drv += RDW(0, p, L"EnableUlps", 0, 0);
            }
            n += drv;
        }
    }
    n += ScalingFix();
    if (n) LogN(L_REGOPT, n);
    return n;
}

/* ---------- VRAM spoofer: what the registry / WMI (Win32_VideoController) report about the card ---------- */
static void SpoofOn(void) {
    if (g_best < 0) return;
    DWORD64 real = g_gpu[g_best].vramMB;
    static const DWORD steps[] = { 4096, 6144, 8192, 12288, 16384 };
    DWORD target = 16384;
    for (int i = 0; i < 5; i++) if (steps[i] > real) { target = steps[i]; break; }
    if (real >= 16384) return;
    wchar_t p[300]; GpuClassPath(p);
    ULONGLONG bytes = (ULONGLONG)target * 1024 * 1024;
    int a = RegApply(0, p, L"HardwareInformation.qwMemorySize", REG_QWORD, 0, bytes, NULL, 1);
    int b = RegApply(0, p, L"HardwareInformation.MemorySize", REG_DWORD, bytes > 0xFFFFFFFFULL ? 0xFFFFFFFFu : (DWORD)bytes, 0, NULL, 1);
    if (a || b) LogN(L_SPOOF, (int)target);
}
static void SpoofOff(void) { if (RegRestoreAll(1)) Log(L_SPOOF_OFF); }

/* ---------- shader caches (driver + Windows): measured, kept, and pre-read on HDD ---------- */
static int ShaderDirs(wchar_t out[][MAX_PATH], int max) {
    static const wchar_t *rel[] = { L"D3DSCache", L"NVIDIA\\DXCache", L"NVIDIA\\GLCache", L"AMD\\DxCache", L"AMD\\GLCache", L"Intel\\ShaderCache", NULL };
    wchar_t la[MAX_PATH]; int n = 0;
    if (!GetEnvironmentVariableW(L"LOCALAPPDATA", la, MAX_PATH)) return 0;
    for (int i = 0; rel[i] && n < max; i++) {
        swprintf(out[n], MAX_PATH, L"%ls\\%ls", la, rel[i]);
        if (GetFileAttributesW(out[n]) != INVALID_FILE_ATTRIBUTES) n++;
    }
    return n;
}
static ULONGLONG DirSize(const wchar_t *dir, int depth) {
    wchar_t pat[MAX_PATH + 4]; swprintf(pat, MAX_PATH + 4, L"%ls\\*", dir);
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(pat, &fd); ULONGLONG s = 0;
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        if (fd.cFileName[0] == L'.' && (!fd.cFileName[1] || (fd.cFileName[1] == L'.' && !fd.cFileName[2]))) continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (depth < 3 && !(fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
                wchar_t sub[MAX_PATH]; swprintf(sub, MAX_PATH, L"%ls\\%ls", dir, fd.cFileName); s += DirSize(sub, depth + 1);
            }
        } else s += ((ULONGLONG)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return s;
}

/* =====================================================================
 *  DXVK auto-module: eligibility via PE import table, install/remove, and a
 *  per-exe outbound firewall block so a DXVK-boosted game cannot reach the internet.
 * ===================================================================== */
typedef struct {
    DWORD e_lfanew;
} DosHdr;

/* returns: 0 = not eligible/unknown, 1 = D3D9/10/11 found (no D3D12/Vulkan), -1 = modern (D3D12/Vulkan): skip.
 * is64: set to 1 for a 64-bit PE, 0 for 32-bit. */
static int PeScanD3D(const wchar_t *exe, int *is64) {
    *is64 = 0;
    HANDLE f = CreateFileW(exe, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return 0;
    LARGE_INTEGER sz; if (!GetFileSizeEx(f, &sz) || sz.QuadPart < 64 || sz.QuadPart > (200LL << 20)) { CloseHandle(f); return 0; }
    DWORD flen = (DWORD)sz.QuadPart;
    BYTE *buf = (BYTE *)malloc(flen);
    if (!buf) { CloseHandle(f); return 0; }
    DWORD got = 0;
    int ok = ReadFile(f, buf, flen, &got, NULL) && got == flen;
    CloseHandle(f);
    if (!ok || flen < 0x40 || buf[0] != 'M' || buf[1] != 'Z') { free(buf); return 0; }
    DWORD e_lfanew = *(DWORD *)(buf + 0x3C);
    if (e_lfanew == 0 || (ULONGLONG)e_lfanew + 24 > flen) { free(buf); return 0; }
    BYTE *nt = buf + e_lfanew;
    if (nt[0] != 'P' || nt[1] != 'E' || nt[2] != 0 || nt[3] != 0) { free(buf); return 0; }
    WORD machine = *(WORD *)(nt + 4);
    WORD nsec = *(WORD *)(nt + 6);
    WORD optSize = *(WORD *)(nt + 20);
    BYTE *opt = nt + 24;
    if ((ULONGLONG)(opt - buf) + optSize > flen || optSize < 2) { free(buf); return 0; }
    WORD magic = *(WORD *)opt;
    *is64 = (magic == 0x20b);
    (void)machine;
    DWORD ddOff = (magic == 0x20b) ? 112 : 96; /* offset of DataDirectory[] within the optional header */
    DWORD numRva = (optSize >= ddOff + 4) ? *(DWORD *)(opt + (magic == 0x20b ? 108 : 92)) : 0;
    if (numRva < 2 || (ULONGLONG)ddOff + 16 > optSize) { free(buf); return 0; }
    DWORD impRva = *(DWORD *)(opt + ddOff + 8);   /* DataDirectory[1] = import table */
    DWORD impSize = *(DWORD *)(opt + ddOff + 12);
    if (!impRva || !impSize) { free(buf); return 0; }

    BYTE *sec = opt + optSize;
    if ((ULONGLONG)(sec - buf) + (ULONGLONG)nsec * 40 > flen) { free(buf); return 0; }
    /* RVA -> file offset using the section table */
    DWORD secVA[96], secRaw[96], secSize[96]; int ns = nsec > 96 ? 96 : nsec;
    for (int i = 0; i < ns; i++) {
        BYTE *s = sec + i * 40;
        secVA[i] = *(DWORD *)(s + 12); secSize[i] = *(DWORD *)(s + 8); secRaw[i] = *(DWORD *)(s + 20);
    }
    #define RVA2OFF(rva) ({ DWORD _o = 0; for (int _i = 0; _i < ns; _i++) \
        if ((rva) >= secVA[_i] && (rva) < secVA[_i] + (secSize[_i] ? secSize[_i] : 0x1000)) { _o = secRaw[_i] + ((rva) - secVA[_i]); break; } _o; })
    DWORD impOff = RVA2OFF(impRva);
    if (!impOff || (ULONGLONG)impOff + impSize > flen) { free(buf); return 0; }

    int foundOld = 0, foundModern = 0;
    for (DWORD p = impOff; p + 20 <= impOff + impSize && p + 20 <= flen; p += 20) {
        DWORD nameRva = *(DWORD *)(buf + p + 12);
        DWORD origThunk = *(DWORD *)(buf + p);
        if (!nameRva && !origThunk) break;
        if (!nameRva) continue;
        DWORD nameOff = RVA2OFF(nameRva);
        if (!nameOff || nameOff >= flen) continue;
        char name[64]; DWORD i = 0;
        while (i < 63 && nameOff + i < flen && buf[nameOff + i]) { name[i] = (char)tolower(buf[nameOff + i]); i++; }
        name[i] = 0;
        if (!strcmp(name, "d3d9.dll") || !strcmp(name, "d3d10.dll") || !strcmp(name, "d3d10_1.dll") ||
            !strcmp(name, "d3d10core.dll") || !strcmp(name, "d3d11.dll")) foundOld = 1;
        if (!strcmp(name, "d3d12.dll") || !strcmp(name, "vulkan-1.dll") || !strcmp(name, "openvr_api.dll")) foundModern = 1;
    }
    #undef RVA2OFF
    free(buf);
    if (foundModern) return -1;
    return foundOld ? 1 : 0;
}

/* ---------- cache + download (official doitsujin/dxvk, legacy 1.10.3: Vulkan 1.1, widest hardware support) ---------- */
#define DXVK_VER L"1.10.3"
static void DxvkCacheDir(wchar_t *out) {
    wchar_t ad[MAX_PATH];
    if (SHGetFolderPathW(NULL, CSIDL_APPDATA, NULL, 0, ad) != S_OK) GetTempPathW(MAX_PATH, ad);
    swprintf(out, MAX_PATH, L"%ls\\ArasDeveloper\\GameBooster\\dxvk-" DXVK_VER, ad);
}
static int HasTar(wchar_t *out) {
    wchar_t sys[MAX_PATH]; GetSystemDirectoryW(sys, MAX_PATH);
    swprintf(out, MAX_PATH, L"%ls\\tar.exe", sys);
    return GetFileAttributesW(out) != INVALID_FILE_ATTRIBUTES;
}
static void DxvkUrlOverridePath(wchar_t *out) { /* the user can drop a mirror/proxy link here if github.com is blocked for them */
    wchar_t ad[MAX_PATH];
    if (SHGetFolderPathW(NULL, CSIDL_APPDATA, NULL, 0, ad) != S_OK) GetTempPathW(MAX_PATH, ad);
    swprintf(out, MAX_PATH, L"%ls\\ArasDeveloper\\GameBooster\\dxvk_url.txt", ad);
}
static int IsOfficialDxvk(const wchar_t *path) {
    HCRYPTPROV pr = 0; HCRYPTHASH hh = 0; BYTE buf[65536], out[32]; DWORD n = 0, len = 32; char hex[65] = "";
    FILE *f = _wfopen(path, L"rb"); if (!f) return 0;
    if (CryptAcquireContextW(&pr, NULL, NULL, PROV_RSA_AES, CRYPT_VERIFYCONTEXT) && CryptCreateHash(pr, CALG_SHA_256, 0, 0, &hh)) {
        while ((n = (DWORD)fread(buf, 1, sizeof buf, f)) > 0) CryptHashData(hh, buf, n, 0);
        if (CryptGetHashParam(hh, HP_HASHVAL, out, &len, 0)) for (int i = 0; i < 32; i++) sprintf(hex + i * 2, "%02x", out[i]);
    }
    if (hh) CryptDestroyHash(hh);
    if (pr) CryptReleaseContext(pr, 0);
    fclose(f);
    return !strcmp(hex, "8d1a3c912761b450c879f98478ae64f6f6639e40ce6848170a0f6b8596fd53c6");
}
static int DownloadDxvkTarball(const wchar_t *tgz) {
    wchar_t url[256];
    swprintf(url, 256, L"https://github.com/doitsujin/dxvk/releases/download/v" DXVK_VER L"/dxvk-" DXVK_VER L".tar.gz");
    if (SUCCEEDED(URLDownloadToFileW(NULL, url, tgz, 0, NULL)) && IsOfficialDxvk(tgz)) return 1;
    DeleteFileW(tgz);
    wchar_t ovPath[MAX_PATH], ov[512] = L"";
    DxvkUrlOverridePath(ovPath);
    FILE *f = _wfopen(ovPath, L"rb");
    if (!f) { /* first time: leave a template so the user can find and fill it in without hunting for the path */
        wchar_t dir[MAX_PATH]; wcscpy(dir, ovPath); wchar_t *s = wcsrchr(dir, L'\\'); if (s) *s = 0;
        SHCreateDirectoryExW(NULL, dir, NULL);
        FILE *t = _wfopen(ovPath, L"wb");
        if (t) { fputws(L"# If GitHub is blocked, put ONE direct .tar.gz download link below (no comments on that line):\n", t); fclose(t); }
    } else {
        char raw[1024]; size_t n = fread(raw, 1, 1023, f); raw[n] = 0; fclose(f);
        char *p = raw;
        while (*p) { /* first non-comment, non-blank line */
            char *eol = strchr(p, '\n'); if (eol) *eol = 0;
            size_t L = strlen(p); while (L && (p[L - 1] == '\r' || p[L - 1] == ' ')) p[--L] = 0;
            if (p[0] && p[0] != '#') { MultiByteToWideChar(CP_UTF8, 0, p, -1, ov, 512); break; }
            if (!eol) break; p = eol + 1;
        }
    }
    if (ov[0] && SUCCEEDED(URLDownloadToFileW(NULL, ov, tgz, 0, NULL)) && IsOfficialDxvk(tgz)) return 1;
    DeleteFileW(tgz);
    wchar_t pathForLog[MAX_PATH]; DxvkUrlOverridePath(pathForLog);
    LogS(L_DXVK_BLOCKED, pathForLog);
    return 0;
}
static int DxvkCached(void) {
    wchar_t dir[MAX_PATH], a[MAX_PATH], c[MAX_PATH]; DxvkCacheDir(dir);
    swprintf(a, MAX_PATH, L"%ls\\x32\\d3d11.dll", dir); swprintf(c, MAX_PATH, L"%ls\\x64\\d3d11.dll", dir);
    return GetFileAttributesW(a) != INVALID_FILE_ATTRIBUTES && GetFileAttributesW(c) != INVALID_FILE_ATTRIBUTES;
}
static int WriteAtomic(const wchar_t *p, const char *b, size_t len);
static int EnsureDxvkCache(void) { /* DXVK travels inside the exe: nothing to download */
    wchar_t dir[MAX_PATH], sub[MAX_PATH], p[MAX_PATH]; DxvkCacheDir(dir);
    static const wchar_t *names[] = { L"d3d9.dll", L"d3d10core.dll", L"d3d11.dll", L"dxgi.dll" };
    for (int a = 0; a < 2; a++) {
        swprintf(sub, MAX_PATH, L"%ls\\%ls", dir, a ? L"x64" : L"x32"); SHCreateDirectoryExW(NULL, sub, NULL);
        for (int i = 0; i < 4; i++) {
            HRSRC r = FindResourceW(NULL, MAKEINTRESOURCEW(201 + a * 10 + i), (LPCWSTR)RT_RCDATA);
            if (!r) return 0;
            DWORD size = SizeofResource(NULL, r); const char *data = LockResource(LoadResource(NULL, r));
            swprintf(p, MAX_PATH, L"%ls\\%ls", sub, names[i]);
            WIN32_FILE_ATTRIBUTE_DATA fa;
            if (GetFileAttributesExW(p, GetFileExInfoStandard, &fa) && fa.nFileSizeLow == size) continue;
            if (!WriteAtomic(p, data, size)) return 0;
        }
    }
    return 1;
}

#define DXVK_FILES_N 4
static const wchar_t *DXVK_FILES[DXVK_FILES_N] = { L"d3d9.dll", L"d3d10core.dll", L"d3d11.dll", L"dxgi.dll" };
#define DXVK_DB REG_APP L"\\DxvkInstalls"

static int ArasCompanion(const wchar_t *p) { /* our companion's d3d11.dll: chain with it, don't treat as foreign */
    static char b[1 << 20]; FILE *f = _wfopen(p, L"rb"); if (!f) return 0;
    size_t n = fread(b, 1, sizeof(b), f); fclose(f);
    for (size_t i = 0; i + 16 <= n; i++) if (!memcmp(b + i, "ARASLOWSPEC_MARK", 16)) return 1;
    return 0;
}
static int DxvkAlreadyPresent(const wchar_t *root) { /* the game folder already ships one of these: don't touch it */
    for (int i = 0; i < DXVK_FILES_N; i++) {
        wchar_t p[MAX_PATH]; swprintf(p, MAX_PATH, L"%ls\\%ls", root, DXVK_FILES[i]);
        if (GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES && !ArasCompanion(p)) return 1;
    }
    return 0;
}
#define DXVK_EXE_DB REG_APP L"\\DxvkExes" /* root -> exe path, so Remove can also drop the matching firewall rule */
static void FwRuleName(const wchar_t *exe, wchar_t *out);
static int NetBlockOn(const wchar_t *exe);
static void NetBlockOff(const wchar_t *exe);

static int RemoveDxvk(const wchar_t *root);
static int InstallDxvk(const wchar_t *root, const wchar_t *exe, int is64) {
    if (!EnsureDxvkCache()) return 0;
    if (DxvkAlreadyPresent(root)) return -1; /* signals "skipped: already has its own files" */
    wchar_t dir[MAX_PATH]; DxvkCacheDir(dir);
    int n = 0;
    for (int i = 0; i < DXVK_FILES_N; i++) {
        wchar_t src[MAX_PATH], dst[MAX_PATH];
        swprintf(src, MAX_PATH, L"%ls\\%ls\\%ls", dir, is64 ? L"x64" : L"x32", DXVK_FILES[i]);
        swprintf(dst, MAX_PATH, L"%ls\\%ls", root, DXVK_FILES[i]);
        if (ArasCompanion(dst)) swprintf(dst, MAX_PATH, L"%ls\\aras_next.dll", root);
        if (GetFileAttributesW(src) != INVALID_FILE_ATTRIBUTES && CopyFileW(src, dst, FALSE)) n++;
    }
    if (n) {
        RegSetDword(HKEY_CURRENT_USER, DXVK_DB, root, 1);
        RegSetStr(HKEY_CURRENT_USER, DXVK_EXE_DB, root, exe);
        if (!NetBlockOn(exe)) { RemoveDxvk(root); return 0; } /* keeps this game offline for as long as DXVK stays installed for it */
    }
    return n;
}
static int RemoveDxvk(const wchar_t *root) {
    int n = 0, failed = 0;
    for (int i = 0; i < DXVK_FILES_N; i++) {
        wchar_t p[MAX_PATH]; swprintf(p, MAX_PATH, L"%ls\\%ls", root, DXVK_FILES[i]);
        if (ArasCompanion(p)) swprintf(p, MAX_PATH, L"%ls\\aras_next.dll", root);
        if (GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES) { if (DeleteFileW(p)) n++; else failed = 1; }
    }
    if (failed) return n; /* game still running: keep the record (and the offline rule) and retry later */
    wchar_t exe[MAX_PATH];
    if (RegGetStr(HKEY_CURRENT_USER, DXVK_EXE_DB, root, exe, MAX_PATH)) NetBlockOff(exe);
    RegDelValue(HKEY_CURRENT_USER, DXVK_DB, root);
    RegDelValue(HKEY_CURRENT_USER, DXVK_EXE_DB, root);
    return n;
}
static int DxvkInstalledFor(const wchar_t *root);
static int RemoveAllDxvkLeftovers(void) { /* used when the module is switched off, or on a full Restore */
    HKEY k; int n = 0;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, DXVK_DB, 0, KEY_READ, &k) != 0) return 0;
    for (DWORD i = 0;;) {
        wchar_t nm[MAX_PATH]; DWORD nl = MAX_PATH;
        if (RegEnumValueW(k, i, nm, &nl, NULL, NULL, NULL, NULL) != 0) break;
        n += RemoveDxvk(nm);
        if (DxvkInstalledFor(nm)) i++; /* could not remove: skip, keep for next time */
    }
    RegCloseKey(k);
    return n;
}
static void ExeDir(const wchar_t *exe, wchar_t *dir) {
    wcsncpy(dir, exe, MAX_PATH - 1); dir[MAX_PATH - 1] = 0;
    wchar_t *s = wcsrchr(dir, L'\\'); if (s) *s = 0;
}
static int DxvkInstalledFor(const wchar_t *root) { return RegGetDword(HKEY_CURRENT_USER, DXVK_DB, root, 0) != 0; }

/* ---------- per-exe outbound firewall block: keeps a DXVK install strictly offline ---------- */
static void FwRuleName(const wchar_t *exe, wchar_t *out) { swprintf(out, 64, L"ArasOffline_%08lx", (unsigned long)FnvW(exe)); }
static const GUID ARAS_CLSID_Pol = {0xe2b3c97f,0x6ae1,0x41ac,{0x81,0x7a,0xf6,0xf9,0x21,0x66,0xd7,0xdd}};
static const GUID ARAS_CLSID_Rule = {0x2c5bc43e,0x3369,0x4c33,{0xab,0x0c,0xbe,0x94,0x69,0x67,0x7a,0xf4}};
static const GUID ARAS_IID_Pol = {0x98325047,0xc671,0x4174,{0x8d,0x81,0xde,0xfc,0xd3,0xf0,0x31,0x86}};
static const GUID ARAS_IID_Rule = {0xaf230d27,0xbaba,0x4e42,{0xac,0xed,0xf5,0x24,0xf2,0x2c,0xfc,0xe2}};
static int FwRule(const wchar_t *name, const wchar_t *exe) { /* exe == NULL removes */
    HRESULT ci = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    INetFwPolicy2 *pol = NULL; INetFwRules *rules = NULL; int ok = 0;
    if (SUCCEEDED(CoCreateInstance(&ARAS_CLSID_Pol, NULL, CLSCTX_INPROC_SERVER, &ARAS_IID_Pol, (void **)&pol))
        && SUCCEEDED(INetFwPolicy2_get_Rules(pol, &rules))) {
        BSTR n = SysAllocString(name);
        if (!exe) ok = SUCCEEDED(INetFwRules_Remove(rules, n));
        else {
            INetFwRule *r = NULL;
            if (SUCCEEDED(CoCreateInstance(&ARAS_CLSID_Rule, NULL, CLSCTX_INPROC_SERVER, &ARAS_IID_Rule, (void **)&r))) {
                BSTR a = SysAllocString(exe);
                INetFwRule_put_Name(r, n); INetFwRule_put_ApplicationName(r, a);
                INetFwRule_put_Direction(r, NET_FW_RULE_DIR_OUT); INetFwRule_put_Action(r, NET_FW_ACTION_BLOCK);
                INetFwRule_put_Profiles(r, NET_FW_PROFILE2_ALL); INetFwRule_put_Enabled(r, VARIANT_TRUE);
                ok = SUCCEEDED(INetFwRules_Add(rules, r));
                SysFreeString(a); INetFwRule_Release(r);
            }
        }
        SysFreeString(n);
    }
    if (rules) INetFwRules_Release(rules);
    if (pol) INetFwPolicy2_Release(pol);
    if (SUCCEEDED(ci)) CoUninitialize();
    return ok;
}
static int FwActive(void) { /* firewall really on for every network type in use now */
    HRESULT ci = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    INetFwPolicy2 *pol = NULL; int ok = 0; long types = 0;
    if (SUCCEEDED(CoCreateInstance(&ARAS_CLSID_Pol, NULL, CLSCTX_INPROC_SERVER, &ARAS_IID_Pol, (void **)&pol))) {
        if (SUCCEEDED(INetFwPolicy2_get_CurrentProfileTypes(pol, &types))) {
            ok = types != 0;
            for (int b = 1; b <= 4; b <<= 1) { VARIANT_BOOL on = VARIANT_FALSE;
                if ((types & b) && (FAILED(INetFwPolicy2_get_FirewallEnabled(pol, (NET_FW_PROFILE_TYPE2)b, &on)) || !on)) ok = 0; }
        }
        INetFwPolicy2_Release(pol);
    }
    if (SUCCEEDED(ci)) CoUninitialize();
    return ok;
}
static int NetBlockOn(const wchar_t *exe) {
    wchar_t rn[64]; FwRuleName(exe, rn);
    if (!FwActive()) return 0;   /* a rule blocks nothing while the firewall is off */
    FwRule(rn, NULL);            /* replace, never pile up duplicates */
    if (!FwRule(rn, exe)) return 0;
    RegSetDword(HKEY_CURRENT_USER, REG_APP L"\\NetBlocks", exe, 1);
    return 1;
}
static void NetBlockOff(const wchar_t *exe) {
    wchar_t rn[64]; FwRuleName(exe, rn);
    FwRule(rn, NULL);
    RegDelValue(HKEY_CURRENT_USER, REG_APP L"\\NetBlocks", exe);
}
static int RemoveAllNetBlockLeftovers(void) {
    HKEY k; int n = 0;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, REG_APP L"\\NetBlocks", 0, KEY_READ, &k) != 0) return 0;
    for (;;) {
        wchar_t nm[MAX_PATH]; DWORD nl = MAX_PATH;
        if (RegEnumValueW(k, 0, nm, &nl, NULL, NULL, NULL, NULL) != 0) break;
        NetBlockOff(nm); n++;
    }
    RegCloseKey(k);
    return n;
}

/* ---------- file-cache preloader (HDD only): sequential reads instead of random seeks ---------- */
typedef struct { wchar_t *path; ULONGLONG size; int pri; } FE;
static FE *g_fe; static int g_nfe, g_capfe;
static wchar_t g_exeDir[MAX_PATH];

static struct { wchar_t exe[MAX_PATH], root[MAX_PATH]; volatile LONG stop; } P;   /* one preload session */
static void ScanDir(const wchar_t *dir, int depth, int shader) {
    wchar_t pat[MAX_PATH + 4];
    swprintf(pat, MAX_PATH + 4, L"%ls\\*", dir);
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (P.stop) break;
        if (fd.cFileName[0] == L'.' && (fd.cFileName[1] == 0 || (fd.cFileName[1] == L'.' && fd.cFileName[2] == 0))) continue;
        wchar_t full[MAX_PATH];
        if (swprintf(full, MAX_PATH, L"%ls\\%ls", dir, fd.cFileName) < 0) continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) && depth < 6) ScanDir(full, depth + 1, shader);
        } else {
            ULONGLONG sz = ((ULONGLONG)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
            if (sz >= (shader ? 1024u : 256u * 1024u) && g_nfe < 40000) {
                if (g_nfe == g_capfe) { int nc = g_capfe ? g_capfe * 2 : 1024; FE *p = (FE *)realloc(g_fe, nc * sizeof(FE)); if (!p) continue; g_fe = p; g_capfe = nc; }
                if (!(g_fe[g_nfe].path = _wcsdup(full))) continue; g_fe[g_nfe].size = sz;
                /* order: shader caches first, then the exe's own folder (needed at startup), then the rest by size */
                g_fe[g_nfe].pri = shader ? 0 : (_wcsicmp(dir, g_exeDir) == 0 ? 1 : 2);
                g_nfe++;
            }
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}
static int CmpFE(const void *a, const void *b) {
    const FE *x = (const FE *)a, *y = (const FE *)b;
    if (x->pri != y->pri) return x->pri - y->pri;
    return x->size < y->size ? 1 : (x->size > y->size ? -1 : 0);
}

static void GameRoot(const wchar_t *exe, wchar_t *root) {
    wcsncpy(root, exe, MAX_PATH - 1); root[MAX_PATH - 1] = 0;
    wchar_t *sa = StrStrIW(root, L"\\steamapps\\common\\");
    if (sa) {
        wchar_t *p = sa + wcslen(L"\\steamapps\\common\\");
        wchar_t *e = wcschr(p, L'\\');
        if (e) *e = 0;
        return;
    }
    wchar_t *s = wcsrchr(root, L'\\');
    if (s) *s = 0;
}

static void DefragHotFiles(wchar_t hot[][MAX_PATH], int n);
static DWORD WINAPI PreloadRun(LPVOID unused) {
    (void)unused;
    SetThreadPriority(GetCurrentThread(), THREAD_MODE_BACKGROUND_BEGIN);
    MEMORYSTATUSEX ms; ms.dwLength = sizeof ms; GlobalMemoryStatusEx(&ms);
    ULONGLONG budget = ms.ullAvailPhys / 2;
    if (budget > 4ULL * 1024 * 1024 * 1024) budget = 4ULL * 1024 * 1024 * 1024;
    if (ms.ullAvailPhys < 1024ULL * 1024 * 1024) return 0;
    g_nfe = 0;
    wcscpy(g_exeDir, P.exe);
    { wchar_t *s = wcsrchr(g_exeDir, L'\\'); if (s) *s = 0; }
    static wchar_t sd[8][MAX_PATH];
    int nsd = ShaderDirs(sd, 8);
    for (int i = 0; i < nsd; i++) ScanDir(sd[i], 0, 1);
    ScanDir(P.root, 0, 0);
    qsort(g_fe, g_nfe, sizeof(FE), CmpFE);
    BYTE *buf = (BYTE *)VirtualAlloc(NULL, 1 << 20, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    ULONGLONG done = 0;
    DWORD t0 = GetTickCount();
    for (int i = 0; i < g_nfe && !P.stop && buf && GetTickCount() - t0 < 90000; i++) {
        if (g_fe[i].size > budget - done) continue;
        HANDLE f = CreateFileW(g_fe[i].path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                               OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
        if (f == INVALID_HANDLE_VALUE) continue;
        DWORD n;
        while (!P.stop && GetTickCount() - t0 < 90000 && ReadFile(f, buf, 1 << 20, &n, NULL) && n) done += n;
        CloseHandle(f);
        if (done >= budget) break;
    }
    if (buf) VirtualFree(buf, 0, MEM_RELEASE);
    static wchar_t hot[8][MAX_PATH]; int nhot = 0;
    for (int i = 0; i < g_nfe && nhot < 8; i++) if (g_fe[i].pri >= 1) wcscpy(hot[nhot++], g_fe[i].path); /* skip shader-cache entries: real game files only */
    for (int i = 0; i < g_nfe; i++) free(g_fe[i].path);
    g_nfe = 0;
    if (!P.stop) LogN(L_PRELOAD, (int)(done >> 20));
    while (nhot && !P.stop) Sleep(1000);      /* wait for the game to close */
    if (nhot && P.stop == 1) { P.stop = 0; DefragHotFiles(hot, nhot); }
    return 0;
}

/* once per game root (cached, like compression): ask Windows' own built-in defragmenter to consolidate just the
 * handful of files this session actually touched, instead of defragmenting the whole drive */
#define DEFRAG_DB REG_APP L"\\Defragged"
/* 1 = file was fragmented and is now one piece; NTFS only, data stays safe if interrupted */
static int DefragOne(HANDLE vol, const wchar_t *path) {
    HANDLE f = CreateFileW(path, FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return 0;
    STARTING_VCN_INPUT_BUFFER in; in.StartingVcn.QuadPart = 0;
    static ULONGLONG rb[2048]; static BYTE bm[65536]; DWORD got; int ok = 0;
    RETRIEVAL_POINTERS_BUFFER *r = (RETRIEVAL_POINTERS_BUFFER *)rb;
    if (DeviceIoControl(f, FSCTL_GET_RETRIEVAL_POINTERS, &in, sizeof in, rb, sizeof rb, &got, NULL) && r->ExtentCount > 1) {
        LONGLONG need = 0, prev = r->StartingVcn.QuadPart; int sparse = 0;
        for (DWORD e = 0; e < r->ExtentCount; e++) { if (r->Extents[e].Lcn.QuadPart < 0) sparse = 1; need += r->Extents[e].NextVcn.QuadPart - prev; prev = r->Extents[e].NextVcn.QuadPart; }
        STARTING_LCN_INPUT_BUFFER s; s.StartingLcn.QuadPart = 0;
        VOLUME_BITMAP_BUFFER *v = (VOLUME_BITMAP_BUFFER *)bm;
        LONGLONG run = 0, start = 0, total = 1;
        while (!sparse && run < need && s.StartingLcn.QuadPart < total && !P.stop) {   /* find one free hole big enough */
            if (!DeviceIoControl(vol, FSCTL_GET_VOLUME_BITMAP, &s, sizeof s, bm, sizeof bm, &got, NULL) && GetLastError() != ERROR_MORE_DATA) break;
            LONGLONG bits = (LONGLONG)(got - 16) * 8; if (bits > v->BitmapSize.QuadPart) bits = v->BitmapSize.QuadPart;
            if (bits <= 0) break;
            total = v->StartingLcn.QuadPart + v->BitmapSize.QuadPart;
            for (LONGLONG k = 0; k < bits && run < need; k++) {
                if (v->Buffer[k / 8] & (1 << (k % 8))) run = 0;
                else if (!run++) start = v->StartingLcn.QuadPart + k;
            }
            s.StartingLcn.QuadPart = v->StartingLcn.QuadPart + bits;
        }
        if (!sparse && need > 0 && need < 0x7fffffff && run >= need) {
            MOVE_FILE_DATA mv; mv.FileHandle = f; mv.StartingVcn = r->StartingVcn; mv.StartingLcn.QuadPart = start; mv.ClusterCount = (DWORD)need;
            ok = DeviceIoControl(vol, FSCTL_MOVE_FILE, &mv, sizeof mv, NULL, 0, &got, NULL) != 0;
        }
    }
    CloseHandle(f); return ok;
}
static void DefragHotFiles(wchar_t hot[][MAX_PATH], int n) {
    if (RegGetDword(HKEY_CURRENT_USER, DEFRAG_DB, P.root, 0) || !P.root[0] || P.root[1] != L':') return;
    wchar_t vp[8]; swprintf(vp, 8, L"\\\\.\\%lc:", P.root[0]);
    HANDLE vol = CreateFileW(vp, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (vol == INVALID_HANDLE_VALUE) return;
    int done = 0;
    for (int i = 0; i < n && !P.stop; i++) done += DefragOne(vol, hot[i]);
    CloseHandle(vol);
    if (!P.stop) RegSetDword(HKEY_CURRENT_USER, DEFRAG_DB, P.root, 1);
    if (done) LogN(L_DEFRAG, done);
}

/* ---------- FPS via PresentMon (embedded) ---------- */
static int IsWow64(void) {
    typedef BOOL (WINAPI *F)(HANDLE, PBOOL);
    F f = (F)GetProcAddress(GetModuleHandleW(L"kernel32"), "IsWow64Process");
    BOOL b = FALSE;
    if (f) f(GetCurrentProcess(), &b);
    return b;
}
static void PmPath(wchar_t *out, int id) {
    wchar_t pf[MAX_PATH], d[MAX_PATH];
    if (SHGetFolderPathW(NULL, CSIDL_PROGRAM_FILES, NULL, 0, pf) != S_OK) wcscpy(pf, L"C:\\Program Files");
    swprintf(d, MAX_PATH, L"%ls\\ArasDeveloper\\GameBooster", pf);
    SHCreateDirectoryExW(NULL, d, NULL);
    swprintf(out, MAX_PATH, L"%ls\\ArasFPS_%d.exe", d, id);
}
static void AppFile(wchar_t *out, const wchar_t *name) { /* a file next to this exe */
    GetModuleFileNameW(NULL, out, MAX_PATH);
    wchar_t *q = wcsrchr(out, L'\\'); if (q && q - out + wcslen(name) + 2 < MAX_PATH) wcscpy(q + 1, name);
}
static int SameAs(const wchar_t *path, const void *data, DWORD sz) {
    FILE *f = _wfopen(path, L"rb"); if (!f) return 0;
    BYTE *m = (BYTE *)malloc(sz + 1); size_t n = m ? fread(m, 1, sz + 1, f) : 0; fclose(f);
    int ok = n == sz && !memcmp(m, data, sz); free(m); return ok;
}
static int ExtractPM(wchar_t *outPath) {
    int id = IsWow64() ? 102 : 101;
    HRSRC r = FindResourceW(NULL, MAKEINTRESOURCEW(id), RT_RCDATA);
    if (!r) return 0;
    HGLOBAL g = LoadResource(NULL, r);
    DWORD sz = SizeofResource(NULL, r);
    void *p = LockResource(g);
    PmPath(outPath, id);
    if (SameAs(outPath, p, sz)) return 1;
    HANDLE f = CreateFileW(outPath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return 0;
    DWORD w; WriteFile(f, p, sz, &w, NULL); CloseHandle(f);
    return w == sz;
}

/* ---------- performance history: per-second FPS ring (for the sparkline) + rolling frame-time buffer (for 1% low) ---------- */
#define FPSHIST_N 150
static LONG g_fpsHist[FPSHIST_N]; static volatile LONG g_fpsHistHead = 0, g_fpsHistCount = 0;
static CRITICAL_SECTION g_csFrame;
#define FRAMEBUF_N 2048
static float g_frameMs[FRAMEBUF_N]; static int g_frameHead = 0, g_frameCount = 0;
static volatile LONG g_low1 = 0; /* 1% low FPS, i.e. the FPS implied by the slowest 1% of recent frames */

static int CmpFloatDesc(const void *a, const void *b) {
    float x = *(const float *)a, y = *(const float *)b;
    return x < y ? 1 : (x > y ? -1 : 0);
}
static void ComputeLow1(void) {
    EnterCriticalSection(&g_csFrame);
    int n = g_frameCount;
    if (n < 20) { LeaveCriticalSection(&g_csFrame); return; }
    static float tmp[FRAMEBUF_N];
    for (int i = 0; i < n; i++) tmp[i] = g_frameMs[(g_frameHead - n + i + FRAMEBUF_N * 4) % FRAMEBUF_N];
    LeaveCriticalSection(&g_csFrame);
    qsort(tmp, n, sizeof(float), CmpFloatDesc);
    int k = n / 100; if (k < 1) k = 1;
    double sum = 0; for (int i = 0; i < k; i++) sum += tmp[i];
    double avgMs = sum / k;
    if (avgMs > 0.01) InterlockedExchange(&g_low1, (LONG)(1000.0 / avgMs + 0.5));
}
static void PushFpsHist(int fps) {
    EnterCriticalSection(&g_cs);
    g_fpsHist[g_fpsHistHead] = fps;
    g_fpsHistHead = (g_fpsHistHead + 1) % FPSHIST_N;
    if (g_fpsHistCount < FPSHIST_N) g_fpsHistCount++;
    LeaveCriticalSection(&g_cs);
}

static volatile LONG g_overlaySafe = 0;
static int Split(char *s, char **f, int max) { int n = 0; f[n++] = s; for (; *s && n < max; s++) if (*s == ',') { *s = 0; f[n++] = s + 1; } return n; }
static DWORD WINAPI PMReader(LPVOID arg) {
    HANDLE rd = (HANDLE)arg;
    char buf[8192], line[2048];
    DWORD n; size_t lineLen = 0;
    int header = 1, msCol = -1, scCol = -1, pmCol = -1;
    DWORD t0 = GetTickCount();
    struct { char id[24]; int n; double ms; int legacy; } sc[8]; int nsc = 0;
    double totalMs = 0; LONG total = 0;
    g_frameHead = 0; g_frameCount = 0; g_fpsHistHead = 0; g_fpsHistCount = 0; g_low1 = 0;
    while (ReadFile(rd, buf, sizeof buf, &n, NULL) && n) {
        for (DWORD i = 0; i < n; i++) {
            char c = buf[i];
            if (c == '\r') continue;
            if (c != '\n') { if (lineLen < sizeof line - 1) line[lineLen++] = c; continue; }
            line[lineLen] = 0; lineLen = 0;
            char *f[48]; int nf = Split(line, f, 48);
            if (header) {
                for (int k = 0; k < nf; k++) {
                    if (!_stricmp(f[k], "msBetweenPresents")) msCol = k;
                    else if (!_stricmp(f[k], "SwapChainAddress")) scCol = k;
                    else if (!_stricmp(f[k], "PresentMode")) pmCol = k;
                }
                if (msCol >= 0) header = 0;
                continue;
            }
            if (msCol < 0 || msCol >= nf) continue;
            double ms = atof(f[msCol]);
            if (ms <= 0 || ms >= 2000) continue;
            const char *id = scCol >= 0 && scCol < nf ? f[scCol] : "0";
            int k = 0; while (k < nsc && strncmp(sc[k].id, id, 23)) k++;
            if (k == nsc) { if (nsc == 8) continue; memset(&sc[k], 0, sizeof sc[k]); strncpy(sc[k].id, id, 23); nsc++; }
            sc[k].n++; sc[k].ms += ms;
            sc[k].legacy = pmCol < 0 || pmCol >= nf || strstr(f[pmCol], "Legacy") != NULL;
            int main = 0; for (int j = 1; j < nsc; j++) if (sc[j].n > sc[main].n) main = j;
            if (k == main) {
                EnterCriticalSection(&g_csFrame);
                g_frameMs[g_frameHead] = (float)ms;
                g_frameHead = (g_frameHead + 1) % FRAMEBUF_N;
                if (g_frameCount < FRAMEBUF_N) g_frameCount++;
                LeaveCriticalSection(&g_csFrame);
            }
        }
        DWORD now = GetTickCount();
        if (now - t0 >= 1000 && nsc) {
            int main = 0; for (int j = 1; j < nsc; j++) if (sc[j].n > sc[main].n) main = j;
            int fps = (int)(sc[main].n * 1000.0 / sc[main].ms + 0.5);
            total += sc[main].n; totalMs += sc[main].ms;
            InterlockedExchange(&g_fps, fps);
            InterlockedExchange(&g_fpsAvg, (LONG)(total * 1000.0 / totalMs + 0.5));
            InterlockedExchange(&g_overlaySafe, !sc[main].legacy);   /* exclusive full screen: stay off it */
            ComputeLow1();
            PushFpsHist(fps);
            g_fpsLast = now; g_fpsOn = 1;
            nsc = 0; t0 = now;
        }
    }
    CloseHandle(rd);
    return 0;
}

static void StartFps(DWORD pid) {
    g_fps = 0; g_fpsAvg = 0; g_fpsOn = 0; g_fpsLast = 0; g_overlaySafe = 0;
    wchar_t pm[MAX_PATH];
    if (!ExtractPM(pm)) return;
    SECURITY_ATTRIBUTES sa = { sizeof sa, NULL, TRUE };
    HANDLE rd, wr;
    if (!CreatePipe(&rd, &wr, &sa, 1 << 16)) return;
    SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0);
    HANDLE nul = CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, NULL);
    STARTUPINFOW si; memset(&si, 0, sizeof si); si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW; si.wShowWindow = SW_HIDE;
    si.hStdOutput = wr; si.hStdError = nul; si.hStdInput = nul;
    PROCESS_INFORMATION pi;
    wchar_t cmd[MAX_PATH + 128];
    swprintf(cmd, MAX_PATH + 128, L"\"%ls\" -process_id %lu -output_stdout -session_name ArasFPS -stop_existing_session", pm, (unsigned long)pid);
    BOOL ok = CreateProcessW(NULL, cmd, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi);
    CloseHandle(wr);
    if (nul != INVALID_HANDLE_VALUE) CloseHandle(nul);
    if (!ok) { CloseHandle(rd); return; }
    B.pm = pi.hProcess; CloseHandle(pi.hThread);
    B.pmThread = CreateThread(NULL, 0, PMReader, rd, 0, NULL);
}
static void FpsTraceStop(void) {
    struct { EVENT_TRACE_PROPERTIES p; wchar_t name[64], file[64]; } t;
    memset(&t, 0, sizeof t); t.p.Wnode.BufferSize = sizeof t;
    t.p.LoggerNameOffset = sizeof t.p; t.p.LogFileNameOffset = sizeof t.p + sizeof t.name;
    ControlTraceW(0, L"ArasFPS", &t.p, EVENT_TRACE_CONTROL_STOP);
}
static void StopFps(void) {
    int had = B.pm != NULL;
    if (B.pm) { TerminateProcess(B.pm, 0); WaitForSingleObject(B.pm, 1500); CloseHandle(B.pm); B.pm = NULL; }
    if (B.pmThread) { WaitForSingleObject(B.pmThread, 1500); CloseHandle(B.pmThread); B.pmThread = NULL; }
    g_fpsOn = 0; g_fps = 0;
    if (had) FpsTraceStop();
}

/* =====================================================================
 *  Game graphics database + smart backup
 * ===================================================================== */
typedef enum { F_KV, F_INI, F_XA, F_XI } Fmt;
/* mode: 0 = set exactly, 1 = cap (never above), 2 = floor (never below), 3 = bool limiter (turn OFF only) */
typedef struct { const char *sec; const char *key; int mode; const char *v[3]; int add; } Rule;
typedef struct { const wchar_t *game; const wchar_t *exe; const wchar_t *path; Fmt fmt; const Rule *r; int n; } GameDef;

static const Rule R_MC[] = {
    { NULL, "renderDistance", 1, { "6", "10", "32" }, 0 },
    { NULL, "simulationDistance", 1, { "5", "8", "32" }, 0 },
    { NULL, "graphicsMode", 1, { "0", "1", "2" }, 0 },
    { NULL, "fancyGraphics", 3, { "0", "1", "1" }, 0 },
    { NULL, "particles", 2, { "2", "1", "0" }, 0 },
    { NULL, "ao", 3, { "0", "1", "1" }, 0 },
    { NULL, "entityShadows", 3, { "0", "1", "1" }, 0 },
    { NULL, "mipmapLevels", 1, { "0", "2", "4" }, 0 },
    { NULL, "biomeBlendRadius", 1, { "0", "1", "3" }, 0 },
    { NULL, "entityDistanceScaling", 1, { "0.5", "0.75", "1.0" }, 0 },
    { NULL, "fullscreen", 4, { "1", "1", "1" }, 0 },            /* fullscreen fix */
};
static const Rule R_GTA5[] = {
    { NULL, "TextureQuality", 1, { "0", "1", "2" }, 0 },
    { NULL, "ShaderQuality", 1, { "0", "1", "2" }, 0 },
    { NULL, "ShadowQuality", 1, { "0", "1", "3" }, 0 },
    { NULL, "ReflectionQuality", 1, { "0", "1", "3" }, 0 },
    { NULL, "ReflectionMSAA", 1, { "0", "0", "2" }, 0 },
    { NULL, "SSAO", 1, { "0", "1", "2" }, 0 },
    { NULL, "AnisotropicFiltering", 1, { "0", "2", "16" }, 0 },
    { NULL, "MSAA", 1, { "0", "0", "2" }, 0 },
    { NULL, "Tessellation", 1, { "0", "1", "3" }, 0 },
    { NULL, "GrassQuality", 1, { "0", "1", "3" }, 0 },
    { NULL, "ParticleQuality", 1, { "0", "1", "2" }, 0 },
    { NULL, "WaterQuality", 1, { "0", "1", "2" }, 0 },
    { NULL, "PostFX", 1, { "0", "1", "3" }, 0 },
    { NULL, "DoF", 3, { "0", "0", "1" }, 0 },
    { NULL, "MotionBlurStrength", 1, { "0", "0.3", "1" }, 0 },
    { NULL, "Windowed", 5, { "1", "2", NULL }, 0 },             /* windowed -> borderless fullscreen */
};
static const Rule R_ROBLOX[] = {
    { NULL, "GraphicsQualityLevel", 1, { "3", "5", "10" }, 0 },
};
/* Unreal Engine games: the engine's own scalability groups. sg.ResolutionQuality < 100 makes the engine render at a
 * lower internal resolution and upscale it to the output (the engine's built-in TAAU/TSR upscaling). */
static const Rule R_UE[] = {
    { "ScalabilityGroups", "sg.ResolutionQuality", 1, { "70", "85", "100" }, 1 },
    { "ScalabilityGroups", "sg.ViewDistanceQuality", 1, { "0", "1", "3" }, 1 },
    { "ScalabilityGroups", "sg.AntiAliasingQuality", 1, { "0", "1", "3" }, 1 },
    { "ScalabilityGroups", "sg.ShadowQuality", 1, { "0", "1", "3" }, 1 },
    { "ScalabilityGroups", "sg.PostProcessQuality", 1, { "0", "1", "3" }, 1 },
    { "ScalabilityGroups", "sg.TextureQuality", 1, { "1", "2", "3" }, 1 },
    { "ScalabilityGroups", "sg.EffectsQuality", 1, { "0", "1", "3" }, 1 },
    { "ScalabilityGroups", "sg.FoliageQuality", 1, { "0", "1", "3" }, 1 },
    { "ScalabilityGroups", "sg.ShadingQuality", 1, { "0", "1", "3" }, 1 },
    { "/Script/Engine.GameUserSettings", "FullscreenMode", 5, { "2", "1", NULL }, 0 },            /* windowed -> fullscreen */
    { "/Script/Engine.GameUserSettings", "LastConfirmedFullscreenMode", 5, { "2", "1", NULL }, 0 },
    { "/Script/Engine.GameUserSettings", "PreferredFullscreenMode", 5, { "2", "1", NULL }, 0 },
};
/* Deep config patcher: engine console variables the game menu never exposes (Engine.ini [SystemSettings]).
 * Only for low/mid hardware; "@V50" = 50% of the GPU's real VRAM. Never applied to games with an anti-cheat. */
static const Rule R_UE_DEEP[] = {
    { "SystemSettings", "r.Shadow.MaxResolution", 1, { "512", "1024", NULL }, 1 },
    { "SystemSettings", "r.Shadow.MaxCSMResolution", 1, { "1024", "1536", NULL }, 1 },
    { "SystemSettings", "r.Shadow.CSM.MaxCascades", 1, { "1", "2", NULL }, 1 },
    { "SystemSettings", "r.Shadow.DistanceScale", 1, { "0.6", "0.8", NULL }, 1 },
    { "SystemSettings", "r.ViewDistanceScale", 1, { "0.6", "0.8", NULL }, 1 },
    { "SystemSettings", "foliage.DensityScale", 1, { "0.4", "0.7", NULL }, 1 },
    { "SystemSettings", "grass.DensityScale", 1, { "0.4", "0.7", NULL }, 1 },
    { "SystemSettings", "r.LightShaftQuality", 1, { "0", "1", NULL }, 1 },
    { "SystemSettings", "r.DepthOfFieldQuality", 1, { "0", "1", NULL }, 1 },
    { "SystemSettings", "r.MotionBlurQuality", 1, { "0", "2", NULL }, 1 },
    { "SystemSettings", "r.BloomQuality", 1, { "1", "3", NULL }, 1 },
    { "SystemSettings", "r.SSR.Quality", 1, { "0", "2", NULL }, 1 },
    { "SystemSettings", "r.MaxAnisotropy", 1, { "2", "8", NULL }, 1 },
    { "SystemSettings", "r.HDR.EnableHDROutput", 1, { "0", "0", NULL }, 1 },
    { "SystemSettings", "r.Streaming.PoolSize", 1, { "@V50", "@V60", NULL }, 1 },
    { "SystemSettings", "r.ShaderPipelineCache.Enabled", 2, { "1", "1", NULL }, 1 },
};
#define NR(a) (int)(sizeof(a) / sizeof((a)[0]))
static const Rule R_BETH[] = {
    { "Display", "iShadowMapResolution", 1, { "1024", "2048", "4096" }, 0 },
    { "Display", "fShadowDistance", 1, { "2000", "4000", "8000" }, 0 },
    { "Display", "iMaxAnisotropy", 1, { "4", "8", "16" }, 0 },
};
static const GameDef DEFS[] = {
    { L"Skyrim", L"tesv.exe", L"%DOCS%\\My Games\\Skyrim\\SkyrimPrefs.ini", F_INI, R_BETH, NR(R_BETH) },
    { L"Skyrim SE", L"skyrimse.exe", L"%DOCS%\\My Games\\Skyrim Special Edition\\SkyrimPrefs.ini", F_INI, R_BETH, NR(R_BETH) },
    { L"Fallout 4", L"fallout4.exe", L"%DOCS%\\My Games\\Fallout4\\Fallout4Prefs.ini", F_INI, R_BETH, NR(R_BETH) },
    { L"Minecraft", L"javaw.exe", L"%APPDATA%\\.minecraft\\options.txt", F_KV, R_MC, NR(R_MC) },
    { L"GTA V", L"gta5.exe", L"%DOCS%\\Rockstar Games\\GTA V\\settings.xml", F_XA, R_GTA5, NR(R_GTA5) },
    { L"Roblox", L"robloxplayerbeta.exe", L"%LOCALAPPDATA%\\Roblox\\GlobalBasicSettings_13.xml", F_XI, R_ROBLOX, NR(R_ROBLOX) },
};

static int ProcRunning(const wchar_t *name) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe; pe.dwSize = sizeof pe; int r = 0;
    if (Process32FirstW(snap, &pe)) do { if (_wcsicmp(pe.szExeFile, name) == 0) { r = 1; break; } } while (Process32NextW(snap, &pe));
    CloseHandle(snap);
    return r;
}

static char *ReadAll(const wchar_t *p, size_t *len) {
    FILE *f = _wfopen(p, L"rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    if (sz < 0 || sz > (8 << 20)) { fclose(f); return NULL; }
    char *b = (char *)malloc((size_t)sz + 1);
    if (!b) { fclose(f); return NULL; }
    size_t n = fread(b, 1, (size_t)sz, f); fclose(f);
    b[n] = 0; *len = n;
    return b;
}
static int WriteAtomic(const wchar_t *p, const char *b, size_t len) {
    wchar_t tmp[MAX_PATH + 16]; swprintf(tmp, MAX_PATH + 16, L"%ls.aras.tmp", p);
    FILE *f = _wfopen(tmp, L"wb");
    if (!f) return 0;
    size_t w = fwrite(b, 1, len, f); fclose(f);
    if (w != len) { DeleteFileW(tmp); return 0; }
    if (!MoveFileExW(tmp, p, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) { DeleteFileW(tmp); return 0; }
    return 1;
}
static DWORD FnvB(const char *b, size_t n) {
    DWORD h = 2166136261u;
    for (size_t i = 0; i < n; i++) { h ^= (unsigned char)b[i]; h *= 16777619u; }
    return h;
}

/* ----- smart backup: first original is kept forever + the last 5 distinct snapshots ----- */
static void BackupRoot(wchar_t *out) {
    wchar_t ad[MAX_PATH];
    if (SHGetFolderPathW(NULL, CSIDL_APPDATA, NULL, 0, ad) != S_OK) GetTempPathW(MAX_PATH, ad);
    swprintf(out, MAX_PATH, L"%ls\\ArasDeveloper\\GameBooster\\Backups", ad);
}
static void PruneSnaps(const wchar_t *dir) {
    wchar_t pat[MAX_PATH + 16]; swprintf(pat, MAX_PATH + 16, L"%ls\\snap_*.bak", dir);
    wchar_t names[64][40]; int n = 0;
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do { if (n < 64) { wcsncpy(names[n], fd.cFileName, 39); names[n][39] = 0; n++; } } while (FindNextFileW(h, &fd));
    FindClose(h);
    for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++) if (wcscmp(names[i], names[j]) > 0) { wchar_t t[40]; wcscpy(t, names[i]); wcscpy(names[i], names[j]); wcscpy(names[j], t); }
    for (int i = 0; i < n - 5; i++) { wchar_t f[MAX_PATH + 48]; swprintf(f, MAX_PATH + 48, L"%ls\\%ls", dir, names[i]); DeleteFileW(f); }
}
static void BackupFile(const wchar_t *path, const char *cur, size_t curLen) {
    wchar_t root[MAX_PATH], dir[MAX_PATH], f[MAX_PATH + 48];
    BackupRoot(root);
    swprintf(dir, MAX_PATH, L"%ls\\%08lx_%ls", root, (unsigned long)FnvW(path), BaseName(path));
    SHCreateDirectoryExW(NULL, dir, NULL);
    swprintf(f, MAX_PATH + 48, L"%ls\\original.bak", dir);
    if (GetFileAttributesW(f) == INVALID_FILE_ATTRIBUTES) CopyFileW(path, f, TRUE);
    swprintf(f, MAX_PATH + 48, L"%ls\\target.txt", dir);
    if (GetFileAttributesW(f) == INVALID_FILE_ATTRIBUTES) {
        FILE *t = _wfopen(f, L"wb");
        if (t) { fwrite(path, sizeof(wchar_t), wcslen(path), t); fclose(t); }
    }
    wchar_t latest[MAX_PATH + 48]; swprintf(latest, MAX_PATH + 48, L"%ls\\latest.bak", dir);
    size_t ll = 0; char *old = ReadAll(latest, &ll);
    int same = old && ll == curLen && FnvB(old, ll) == FnvB(cur, curLen);
    free(old);
    if (!same) {
        SYSTEMTIME st; GetLocalTime(&st);
        swprintf(f, MAX_PATH + 48, L"%ls\\snap_%04d%02d%02d_%02d%02d%02d.bak", dir, st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
        CopyFileW(path, f, FALSE);
        CopyFileW(path, latest, FALSE);
        PruneSnaps(dir);
    }
}

static void BackupAbsent(const wchar_t *path) { /* file did not exist: remember that, so Restore can delete it again */
    wchar_t root[MAX_PATH], dir[MAX_PATH], f[MAX_PATH + 48];
    BackupRoot(root);
    swprintf(dir, MAX_PATH, L"%ls\\%08lx_%ls", root, (unsigned long)FnvW(path), BaseName(path));
    SHCreateDirectoryExW(NULL, dir, NULL);
    swprintf(f, MAX_PATH + 48, L"%ls\\original.bak", dir);
    if (GetFileAttributesW(f) == INVALID_FILE_ATTRIBUTES) {
        swprintf(f, MAX_PATH + 48, L"%ls\\absent.flag", dir);
        FILE *a = _wfopen(f, L"wb"); if (a) fclose(a);
    }
    swprintf(f, MAX_PATH + 48, L"%ls\\target.txt", dir);
    if (GetFileAttributesW(f) == INVALID_FILE_ATTRIBUTES) {
        FILE *t = _wfopen(f, L"wb");
        if (t) { fwrite(path, sizeof(wchar_t), wcslen(path), t); fclose(t); }
    }
}

static void UnityRestore(void);
static int RestoreAll(void) {
    wchar_t root[MAX_PATH], pat[MAX_PATH + 4]; int n = 0;
    BackupRoot(root);
    swprintf(pat, MAX_PATH + 4, L"%ls\\*", root);
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(pat, &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || fd.cFileName[0] == L'.' || !wcsncmp(fd.cFileName, L"done_", 5)) continue;
            wchar_t t[MAX_PATH + 48], o[MAX_PATH + 48], ab[MAX_PATH + 48], target[MAX_PATH] = L"";
            swprintf(t, MAX_PATH + 48, L"%ls\\%ls\\target.txt", root, fd.cFileName);
            swprintf(o, MAX_PATH + 48, L"%ls\\%ls\\original.bak", root, fd.cFileName);
            swprintf(ab, MAX_PATH + 48, L"%ls\\%ls\\absent.flag", root, fd.cFileName);
            FILE *f = _wfopen(t, L"rb");
            if (!f) continue;
            size_t r = fread(target, sizeof(wchar_t), MAX_PATH - 1, f); fclose(f);
            target[r] = 0;
            if (!target[0]) continue;
            int ok = 0; WIN32_FILE_ATTRIBUTE_DATA fa;
            if (GetFileAttributesExW(o, GetFileExInfoStandard, &fa)) {
                wchar_t cur[MAX_PATH + 48]; swprintf(cur, MAX_PATH + 48, L"%ls\\%ls\\before_restore.bak", root, fd.cFileName);
                CopyFileW(target, cur, FALSE);
                if (fa.nFileSizeLow || fa.nFileSizeHigh) {
                    ok = CopyFileW(o, target, FALSE) || (SetFileAttributesW(target, FILE_ATTRIBUTE_NORMAL) && CopyFileW(o, target, FALSE));
                    if (ok) n++;
                }
            } else if (GetFileAttributesW(ab) != INVALID_FILE_ATTRIBUTES) {
                if (DeleteFileW(target)) { n++; ok = 1; } else ok = GetLastError() == ERROR_FILE_NOT_FOUND;
            }
            if (ok) { /* next tuning takes a fresh backup of what the user has then */
                wchar_t from[MAX_PATH + 48], to[MAX_PATH + 64];
                swprintf(from, MAX_PATH + 48, L"%ls\\%ls", root, fd.cFileName);
                swprintf(to, MAX_PATH + 64, L"%ls\\done_%lu_%ls", root, (unsigned long)GetTickCount(), fd.cFileName);
                MoveFileW(from, to);
            }
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    UnityRestore();
    RegDeleteKeyW(HKEY_CURRENT_USER, REG_APP L"\\Undone");
    RegDeleteKeyW(HKEY_CURRENT_USER, REG_APP L"\\UndoCount");
    return n;
}

/* ----- rule engine ----- */
static char *Splice(char *b, size_t *len, size_t pos, size_t del, const char *ins) {
    size_t il = strlen(ins);
    char *nb = (char *)realloc(b, *len + il + 1);
    if (!nb) return b;
    b = nb;
    memmove(b + pos + il, b + pos + del, *len - pos - del + 1);
    memcpy(b + pos, ins, il);
    *len = *len - del + il;
    return b;
}
static int VramBudgetMB(void) {
    DWORD64 v = g_best >= 0 ? g_gpu[g_best].vramMB : 0;
    if (g_best < 0 || g_gpu[g_best].integrated || v < 256) v = g_ramMB / 4;
    if (v < 512) v = 512;
    return (int)v;
}
static int IsNum(const char *s, double *d) { char *e; *d = strtod(s, &e); return e != s && *e == 0; }
static int Combine(int mode, const char *old, const char *tgt, char *out) {
    double o, t;
    if (mode == 0) { if (strcmp(old, tgt) == 0) return 0; strcpy(out, tgt); return 1; }
    if (mode == 3) { /* bool limiter: only turns OFF */
        if (strcmp(tgt, "0") != 0 && strcmp(tgt, "false") != 0) return 0;
        if (strcmp(old, "true") == 0) { strcpy(out, "false"); return 1; }
        if (IsNum(old, &o) && o != 0) { strcpy(out, "0"); return 1; }
        return 0;
    }
    if (mode == 4) { /* bool forcer: only turns ON */
        if (strcmp(tgt, "1") != 0 && strcmp(tgt, "true") != 0) return 0;
        if (strcmp(old, "false") == 0) { strcpy(out, "true"); return 1; }
        if (IsNum(old, &o) && o == 0) { strcpy(out, "1"); return 1; }
        return 0;
    }
    if (!IsNum(old, &o) || !IsNum(tgt, &t)) return 0;
    double n = mode == 1 ? (o > t ? t : o) : (o < t ? t : o);
    if (n == o) return 0;
    if (n == (double)(long)n) snprintf(out, 32, "%ld", (long)n); else snprintf(out, 32, "%g", n);
    return 1;
}
static int Pick(const Rule *r, const char *old, const char *tgt, char *nv) {
    if (r->mode == 5) { /* replace value v[0] by v[1] */
        if (!r->v[0] || !r->v[1] || strcmp(old, r->v[0]) != 0) return 0;
        strcpy(nv, r->v[1]); return 1;
    }
    return Combine(r->mode, old, tgt, nv);
}
static int g_ruleTier = 1; /* hardware tier minus what the brain learned for this game */
static int EditRule(char **pb, size_t *plen, Fmt fmt, const Rule *r) {
    const char *tgt = r->v[g_ruleTier];
    char tmpv[24];
    if (r->mode != 5) {
        if (!tgt) return 0;
        if (tgt[0] == '@') { snprintf(tmpv, sizeof tmpv, "%d", VramBudgetMB() * atoi(tgt + 2) / 100); tgt = tmpv; }
    }
    char *b = *pb; size_t len = *plen, klen = strlen(r->key);
    char old[64], nv[40];
    if (fmt == F_KV || fmt == F_INI) {
        char sep = fmt == F_KV ? ':' : '=';
        int inSec = (fmt == F_KV) || (r->sec == NULL);
        size_t pos = 0, secInsert = (size_t)-1;
        while (pos < len) {
            size_t e = pos; while (e < len && b[e] != '\n') e++;
            size_t le = e; if (le > pos && b[le - 1] == '\r') le--;
            if (fmt == F_INI && b[pos] == '[') {
                inSec = 0;
                if (r->sec) {
                    size_t sl = strlen(r->sec);
                    if (le - pos == sl + 2 && strncmp(b + pos + 1, r->sec, sl) == 0 && b[le - 1] == ']') { inSec = 1; secInsert = e < len ? e + 1 : len; }
                }
            } else if (inSec && le - pos > klen && strncmp(b + pos, r->key, klen) == 0 && b[pos + klen] == sep) {
                size_t vs = pos + klen + 1, ol = le - vs;
                if (ol >= sizeof old) return 0;
                memcpy(old, b + vs, ol); old[ol] = 0;
                if (!Pick(r, old, tgt, nv)) return 0;
                *pb = Splice(b, plen, vs, ol, nv);
                return 1;
            }
            pos = e + 1;
        }
        if (fmt == F_INI && r->add && g_ruleTier < 2 && r->sec && r->mode != 5) {
            char line[160];
            if (secInsert != (size_t)-1) {
                snprintf(line, sizeof line, "%s%s=%s\r\n", (secInsert == len && len && b[len - 1] != '\n') ? "\r\n" : "", r->key, tgt);
                *pb = Splice(b, plen, secInsert, 0, line);
            } else {
                snprintf(line, sizeof line, "%s[%s]\r\n%s=%s\r\n", (len && b[len - 1] != '\n') ? "\r\n" : "", r->sec, r->key, tgt);
                *pb = Splice(b, plen, len, 0, line);
            }
            return 1;
        }
        return 0;
    }
    /* XML */
    char pat[96]; char *p, *v, *q;
    if (fmt == F_XA) {
        snprintf(pat, sizeof pat, "<%s ", r->key);
        p = strstr(b, pat); if (!p) return 0;
        char *gt = strchr(p, '>'); if (!gt) return 0;
        v = strstr(p, "value=\""); if (!v || v > gt) return 0;
        v += 7; q = strchr(v, '"'); if (!q || q > gt) return 0;
    } else {
        snprintf(pat, sizeof pat, "name=\"%s\">", r->key);
        p = strstr(b, pat); if (!p) return 0;
        v = p + strlen(pat); q = strchr(v, '<'); if (!q) return 0;
    }
    size_t ol = (size_t)(q - v);
    if (ol >= sizeof old) return 0;
    memcpy(old, v, ol); old[ol] = 0;
    if (!Pick(r, old, tgt, nv)) return 0;
    *pb = Splice(b, plen, (size_t)(v - b), ol, nv);
    return 1;
}
static int ApplyFileEx(const wchar_t *path, Fmt fmt, const Rule *rules, int n, int create) {
    DWORD at = GetFileAttributesW(path);
    int missing = (at == INVALID_FILE_ATTRIBUTES);
    if (missing && !create) return 0;
    if (!missing && (at & (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_DIRECTORY))) return 0; /* read-only = the user locked it */
    size_t len = 0; char *b;
    if (missing) { b = (char *)malloc(1); if (!b) return 0; b[0] = 0; }
    else { b = ReadAll(path, &len); if (!b) return 0; }
    if (len >= 2 && (unsigned char)b[0] == 0xFF && (unsigned char)b[1] == 0xFE) { free(b); return 0; } /* UTF-16: leave alone */
    int ch = 0;
    for (int i = 0; i < n; i++) ch += EditRule(&b, &len, fmt, &rules[i]);
    if (ch && !missing) {
        size_t ol = 0; char *orig = ReadAll(path, &ol);
        if (orig) {
            DWORD now = FnvB(orig, ol), cnt = RegGetDword(HKEY_CURRENT_USER, REG_APP L"\\UndoCount", path, 0);
            if (RegGetDword(HKEY_CURRENT_USER, REG_APP L"\\Undone", path, 0) == now) RegSetDword(HKEY_CURRENT_USER, REG_APP L"\\UndoCount", path, ++cnt);
            RegSetDword(HKEY_CURRENT_USER, REG_APP L"\\Undone", path, now);
            free(orig);
            if (cnt >= 2) ch = 0;
        }
    }
    if (ch) {
        if (missing) BackupAbsent(path);
        else { size_t ol = 0; char *orig = ReadAll(path, &ol); if (orig) { BackupFile(path, orig, ol); free(orig); } }
        if (!WriteAtomic(path, b, len)) ch = 0;
    }
    free(b);
    return ch;
}
static int ApplyFile(const wchar_t *path, Fmt fmt, const Rule *rules, int n) { return ApplyFileEx(path, fmt, rules, n, 0); }
static void ExpandPath(const wchar_t *tpl, wchar_t *out) {
    wchar_t tmp[MAX_PATH];
    const wchar_t *d = wcsstr(tpl, L"%DOCS%");
    if (d) {
        wchar_t docs[MAX_PATH];
        if (SHGetFolderPathW(NULL, CSIDL_PERSONAL, NULL, 0, docs) != S_OK) docs[0] = 0;
        swprintf(tmp, MAX_PATH, L"%ls%ls", docs, d + 6);
    } else wcsncpy(tmp, tpl, MAX_PATH - 1), tmp[MAX_PATH - 1] = 0;
    ExpandEnvironmentStringsW(tmp, out, MAX_PATH);
}

/* ----- Unity games: quality level lives in HKCU\Software\<company>\<product> ----- */
#define UBK REG_APP L"\\Backup\\UnityQuality"
static int TuneUnity(void) {
    DWORD cap = g_tier == 0 ? 1 : 3; int changed = 0;
    HKEY hs;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software", 0, KEY_READ, &hs) != 0) return 0;
    for (DWORD i = 0; i < 4000; i++) {
        wchar_t comp[200]; DWORD cl = 200;
        LONG r = RegEnumKeyExW(hs, i, comp, &cl, NULL, NULL, NULL, NULL);
        if (r == ERROR_NO_MORE_ITEMS) break;
        if (r != 0 || !_wcsicmp(comp, L"Microsoft") || !_wcsicmp(comp, L"Classes") || !_wcsicmp(comp, L"Policies") ||
            !_wcsicmp(comp, L"Wow6432Node") || !_wcsicmp(comp, L"ArasDeveloper") || !_wcsicmp(comp, L"Google")) continue;
        HKEY hc;
        if (RegOpenKeyExW(hs, comp, 0, KEY_READ, &hc) != 0) continue;
        for (DWORD j = 0; j < 400; j++) {
            wchar_t prod[200]; DWORD pl = 200;
            if (RegEnumKeyExW(hc, j, prod, &pl, NULL, NULL, NULL, NULL) != 0) break;
            HKEY hp;
            if (RegOpenKeyExW(hc, prod, 0, KEY_READ | KEY_SET_VALUE, &hp) != 0) continue;
            for (DWORD k = 0; k < 2048; k++) {
                wchar_t vn[200]; DWORD vl = 200, type = 0, val = 0, vs = 4;
                LONG er = RegEnumValueW(hp, k, vn, &vl, NULL, &type, NULL, NULL); /* names only: most PlayerPrefs are long binary blobs */
                if (er == ERROR_NO_MORE_ITEMS) break;
                if (er != 0 || type != REG_DWORD || RegQueryValueExW(hp, vn, NULL, NULL, (BYTE *)&val, &vs) != 0) continue;
                DWORD nv = val; int doit = 0;
                if (g_tier < 2 && _wcsnicmp(vn, L"UnityGraphicsQuality", 20) == 0 && val > cap) { nv = cap; doit = 1; }
                else if (_wcsnicmp(vn, L"Screenmanager Fullscreen mode", 29) == 0 && val >= 2) { nv = 1; doit = 1; }   /* windowed -> fullscreen window */
                else if (_wcsnicmp(vn, L"Screenmanager Is Fullscreen mode", 32) == 0 && val == 0) { nv = 1; doit = 1; }
                if (doit) {
                    wchar_t id[500]; swprintf(id, 500, L"%ls\\%ls\\%ls", comp, prod, vn);
                    if (RegGetDword(HKEY_CURRENT_USER, UBK, id, 0xFFFFFFFF) == 0xFFFFFFFF) RegSetDword(HKEY_CURRENT_USER, UBK, id, val);
                    if (RegSetValueExW(hp, vn, 0, REG_DWORD, (BYTE *)&nv, 4) == 0) changed++;
                }
            }
            RegCloseKey(hp);
        }
        RegCloseKey(hc);
    }
    RegCloseKey(hs);
    return changed;
}
static void UnityRestore(void) {
    HKEY hb;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, UBK, 0, KEY_READ, &hb) != 0) return;
    for (DWORD i = 0; i < 2000; i++) {
        wchar_t id[500]; DWORD il = 500, type = 0, val = 0, vs = 4;
        if (RegEnumValueW(hb, i, id, &il, NULL, &type, (BYTE *)&val, &vs) != 0) break;
        if (type != REG_DWORD) continue;
        wchar_t *s1 = wcschr(id, L'\\'); if (!s1) continue;
        wchar_t *s2 = wcschr(s1 + 1, L'\\'); if (!s2) continue;
        wchar_t path[600]; *s1 = 0; *s2 = 0;
        swprintf(path, 600, L"Software\\%ls\\%ls", id, s1 + 1);
        RegSetDword(HKEY_CURRENT_USER, path, s2 + 1, val);
    }
    RegCloseKey(hb);
    RegDeleteKeyW(HKEY_CURRENT_USER, UBK); /* used once: never re-apply stale values later */
}


/* =====================================================================
 *  Learning database (registry) + game fingerprinting
 * ===================================================================== */
#define GKEY REG_APP L"\\Games"
#define CKEY REG_APP L"\\Compressed"

static void LowerCopy(wchar_t *dst, const wchar_t *src, size_t n) {
    size_t i = 0;
    for (; i + 1 < n && src[i]; i++) dst[i] = (wchar_t)towlower(src[i]);
    dst[i] = 0;
}
static void GameKey(const wchar_t *exe, wchar_t *k) {
    wchar_t lo[200]; LowerCopy(lo, BaseName(exe), 200);
    swprintf(k, 300, GKEY L"\\%ls", lo);
}
static int LearnedHas(const wchar_t *exe) {
    wchar_t k[300]; GameKey(exe, k);
    return RegGetDword(HKEY_CURRENT_USER, k, L"Runs", 0) > 0;
}
static void RecordGame(const wchar_t *exe, int learned) {
    wchar_t k[300], when[40]; GameKey(exe, k);
    DWORD runs = RegGetDword(HKEY_CURRENT_USER, k, L"Runs", 0);
    SYSTEMTIME st; GetLocalTime(&st);
    swprintf(when, 40, L"%04d-%02d-%02d %02d:%02d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute);
    RegSetDword(HKEY_CURRENT_USER, k, L"Runs", runs + 1);
    RegSetStr(HKEY_CURRENT_USER, k, L"Path", exe);
    RegSetStr(HKEY_CURRENT_USER, k, L"LastSeen", when);
    if (learned) RegSetDword(HKEY_CURRENT_USER, k, L"Learned", 1);
    if (runs == 0) InterlockedIncrement(&g_learnedCount);
}
static void RecordPlaytime(const wchar_t *exe, DWORD sec) {
    wchar_t k[300]; GameKey(exe, k);
    RegSetDword(HKEY_CURRENT_USER, k, L"Seconds", RegGetDword(HKEY_CURRENT_USER, k, L"Seconds", 0) + sec);
}
static void RecordPerf(const wchar_t *exe, int avgFps, int low1Fps) {
    if (avgFps <= 0) return;
    wchar_t k[300]; GameKey(exe, k);
    RegSetDword(HKEY_CURRENT_USER, k, L"LastAvgFps", (DWORD)avgFps);
    if (low1Fps > 0) RegSetDword(HKEY_CURRENT_USER, k, L"LastLow1Fps", (DWORD)low1Fps);
    DWORD best = RegGetDword(HKEY_CURRENT_USER, k, L"BestAvgFps", 0);
    if ((DWORD)avgFps > best) RegSetDword(HKEY_CURRENT_USER, k, L"BestAvgFps", (DWORD)avgFps);
}

static int Exists(const wchar_t *dir, const wchar_t *n) {
    wchar_t p[MAX_PATH]; swprintf(p, MAX_PATH, L"%ls\\%ls", dir, n);
    return GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES;
}
static int AnyMatch(const wchar_t *dir, const wchar_t *pat) {
    wchar_t p[MAX_PATH]; swprintf(p, MAX_PATH, L"%ls\\%ls", dir, pat);
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(p, &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    FindClose(h); return 1;
}
/* Looks at what sits next to the exe (engine DLLs, asset archives, store-library path, Steam-API layers...) so games
 * are recognised even when they were not installed through Steam/Epic. Works without touching the game process. */
static int Fingerprint(const wchar_t *exe) {
    wchar_t dir[MAX_PATH], low[MAX_PATH];
    wcsncpy(dir, exe, MAX_PATH - 1); dir[MAX_PATH - 1] = 0;
    wchar_t *s = wcsrchr(dir, L'\\'); if (!s) return 0; *s = 0;
    LowerCopy(low, exe, MAX_PATH);
    int sc = 0;
    if (wcsstr(low, L"\\steamapps\\common\\") || wcsstr(low, L"\\epic games\\") || wcsstr(low, L"\\riot games\\") ||
        wcsstr(low, L"\\gog games\\") || wcsstr(low, L"\\gog galaxy\\games\\") || wcsstr(low, L"\\ubisoft game launcher\\games\\") ||
        wcsstr(low, L"\\origin games\\") || wcsstr(low, L"\\ea games\\") || wcsstr(low, L"\\xboxgames\\") ||
        wcsstr(low, L"\\rockstar games\\") || wcsstr(low, L"\\battle.net\\games\\"))
        sc += 6;
    else if (wcsstr(low, L"\\games\\") || wcsstr(low, L"\\game\\") || wcsstr(low, L"\\steamlibrary\\") || wcsstr(low, L"\\bazi\\"))
        sc += 2;
    if (Exists(dir, L"UnityPlayer.dll")) sc += 4;
    if (Exists(dir, L"GameAssembly.dll")) sc += 2;
    if (wcsstr(low, L"\\binaries\\win64\\") || wcsstr(low, L"\\binaries\\win32\\")) sc += 4;
    if (Exists(dir, L"steam_api.dll") || Exists(dir, L"steam_api64.dll")) sc += 2;
    if (Exists(dir, L"steam_appid.txt")) sc += 1;
    if (Exists(dir, L"steam_emu.ini") || Exists(dir, L"steam_settings") || Exists(dir, L"cream_api.ini")) sc += 2;
    int g = 0;
    static const wchar_t *gl[] = { L"d3d9.dll", L"d3d10.dll", L"d3d11.dll", L"d3d12.dll", L"vulkan-1.dll", NULL };
    for (int i = 0; gl[i]; i++) if (Exists(dir, gl[i])) g++;
    sc += g > 2 ? 2 : g;
    if (AnyMatch(dir, L"fmod*.dll") || Exists(dir, L"bink2w64.dll") || Exists(dir, L"binkw32.dll") || AnyMatch(dir, L"PhysX*.dll") ||
        Exists(dir, L"OpenAL32.dll") || Exists(dir, L"xinput1_3.dll") || AnyMatch(dir, L"*_Data") || AnyMatch(dir, L"wwise*.dll"))
        sc += 1;
    static const wchar_t *ap[] = { L"*.pak", L"*.bsa", L"*.ba2", L"*.vpk", L"*.wad", L"*.pck", L"*.forge", L"*.rpf", L"*.arc",
                                   L"*.big", L"*.bik", L"*.bk2", L"*.xp3", L"*.assets", L"*.bundle", L"*.ucas", NULL };
    wchar_t d2[MAX_PATH]; wcscpy(d2, dir);
    int found = 0;
    for (int up = 0; up < 3 && !found; up++) {
        for (int i = 0; ap[i] && !found; i++) if (AnyMatch(d2, ap[i])) found = 1;
        wchar_t *sl = wcsrchr(d2, L'\\'); if (!sl || sl - d2 < 3) break; *sl = 0;
    }
    if (found) sc += 2;
    WIN32_FILE_ATTRIBUTE_DATA ad;
    if (GetFileAttributesExW(exe, GetFileExInfoStandard, &ad) && ad.nFileSizeHigh == 0 && ad.nFileSizeLow >= 30u * 1024 * 1024) sc += 1;
    return sc;
}
static struct { DWORD h; int sc; } g_fpc[64];
static int g_nfpc = 0;
static int UsesGameApi(const wchar_t *exe);
/* Windows Game Mode keeps the full path of every program it has recognised as a game */
static int WindowsSaysGame(const wchar_t *exe) {
    HKEY k; int hit = 0;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"System\\GameConfigStore\\Children", 0, KEY_READ, &k) != 0) return 0;
    for (DWORD i = 0; !hit && i < 2000; i++) {
        wchar_t sub[200], p[MAX_PATH] = L""; DWORD n = 200, sz = sizeof p - 2;
        if (RegEnumKeyExW(k, i, sub, &n, 0, 0, 0, 0) != 0) break;
        if (RegGetValueW(k, sub, L"MatchedExeFullPath", RRF_RT_REG_SZ, NULL, p, &sz) == 0 && !_wcsicmp(p, exe)) hit = 1;
    }
    RegCloseKey(k);
    return hit;
}
static int Under(const wchar_t *exe, const wchar_t *dir) {
    size_t n = wcslen(dir);
    while (n && dir[n - 1] == L'\\') n--;
    return n > 3 && !_wcsnicmp(exe, dir, n) && exe[n] == L'\\'; /* never a whole drive */
}
static int InStoreFolder(const wchar_t *exe) { /* GOG registry and Epic manifests */
    HKEY k; int hit = 0;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\GOG.com\\Games", 0, KEY_READ | KEY_WOW64_32KEY, &k) == 0) {
        for (DWORD i = 0; !hit && i < 500; i++) {
            wchar_t sub[64], p[MAX_PATH] = L""; DWORD n = 64, sz = sizeof p - 2;
            if (RegEnumKeyExW(k, i, sub, &n, 0, 0, 0, 0) != 0) break;
            if (RegGetValueW(k, sub, L"path", RRF_RT_REG_SZ, NULL, p, &sz) == 0 && Under(exe, p)) hit = 1;
        }
        RegCloseKey(k);
    }
    wchar_t dir[MAX_PATH], pat[MAX_PATH];
    if (hit || !ExpandEnvironmentStringsW(L"%ProgramData%\\Epic\\EpicGamesLauncher\\Data\\Manifests", dir, MAX_PATH)) return hit;
    swprintf(pat, MAX_PATH, L"%ls\\*.item", dir);
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        wchar_t p[MAX_PATH]; swprintf(p, MAX_PATH, L"%ls\\%ls", dir, fd.cFileName);
        FILE *f = _wfopen(p, L"rb"); if (!f) continue;
        static char b[32768]; size_t n = fread(b, 1, sizeof b - 1, f); b[n] = 0; fclose(f);
        const char *q = strstr(b, "\"InstallLocation\""); if (!q) continue;
        q = strchr(q + 17, '"'); if (!q) continue;
        char u[MAX_PATH * 3]; int m = 0;
        for (q++; *q && *q != '"' && m < (int)sizeof u - 1; q++) { if (*q == '\\' && q[1]) q++; u[m++] = *q == '/' ? '\\' : *q; }
        u[m] = 0;
        wchar_t w[MAX_PATH];
        if (MultiByteToWideChar(CP_UTF8, 0, u, -1, w, MAX_PATH) && Under(exe, w)) hit = 1;
    } while (!hit && FindNextFileW(h, &fd));
    FindClose(h);
    return hit;
}
static int EngineUsesGameApi(const wchar_t *exe) { /* old engines import DirectX from their own DLL, not the exe */
    if (UsesGameApi(exe)) return 1;
    static DWORD last; static int lastR; DWORD id = FnvW(exe);
    if (id == last) return lastR;
    wchar_t dir[MAX_PATH], pat[MAX_PATH]; wcsncpy(dir, exe, MAX_PATH - 1); dir[MAX_PATH - 1] = 0;
    wchar_t *sl = wcsrchr(dir, L'\\'); if (!sl) return 0; *sl = 0;
    swprintf(pat, MAX_PATH, L"%ls\\*.dll", dir);
    int found = 0, n = 0; WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(pat, &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (fd.nFileSizeHigh || fd.nFileSizeLow > (32u << 20)) continue;
            wchar_t p[MAX_PATH]; swprintf(p, MAX_PATH, L"%ls\\%ls", dir, fd.cFileName);
            found = UsesGameApi(p);
        } while (!found && ++n < 12 && FindNextFileW(h, &fd));
        FindClose(h);
    }
    last = id; lastR = found;
    return found;
}

static int ScoreCached(const wchar_t *exe) {
    DWORD h = FnvW(exe);
    for (int i = 0; i < g_nfpc && i < 64; i++) if (g_fpc[i].h == h) return g_fpc[i].sc;
    int sc = Fingerprint(exe);
    if (sc < 6 && (WindowsSaysGame(exe) || InStoreFolder(exe))) sc = 6;
    int slot = g_nfpc < 64 ? g_nfpc++ : (int)(h % 64);
    g_fpc[slot].h = h; g_fpc[slot].sc = sc;
    return sc;
}

/* ---------- GPU preference (hybrid laptops / dual GPU PCs): force the strongest GPU ---------- */
#define GPK L"Software\\Microsoft\\DirectX\\UserGpuPreferences"
static void SetGpuPrefFor(const wchar_t *exe) {
    if (g_ngpu < 2 || g_build < 17134) return;
    { HKEY gk; LONG q = ERROR_FILE_NOT_FOUND; if (RegOpenKeyExW(HKEY_CURRENT_USER, GPK, 0, KEY_READ, &gk) == 0) { q = RegQueryValueExW(gk, exe, 0, 0, 0, 0); RegCloseKey(gk); }
      if (q == 0) return; } /* the user already chose for this game: leave it */
    RegSetDword(HKEY_CURRENT_USER, REG_APP L"\\GpuPrefs", exe, 1); /* remember it is ours, for Restore */
    RegSetStr(HKEY_CURRENT_USER, GPK, exe, L"GpuPreference=2;");
}
static int RevertGpuPrefs(void) {
    HKEY k; int n = 0;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, REG_APP L"\\GpuPrefs", 0, KEY_READ | KEY_SET_VALUE, &k) != 0) return 0;
    for (;;) {
        wchar_t nm[MAX_PATH]; DWORD nl = MAX_PATH;
        if (RegEnumValueW(k, 0, nm, &nl, NULL, NULL, NULL, NULL) != 0) break;
        RegDelValue(HKEY_CURRENT_USER, GPK, nm);
        RegDeleteValueW(k, nm); n++;
    }
    RegCloseKey(k);
    return n;
}

static void SetGpuPrefs(void) {
    if (g_ngpu < 2) return;
    int count = 0;
    wchar_t steam[MAX_PATH]; DWORD sz = sizeof steam; HKEY k; steam[0] = 0;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", 0, KEY_READ, &k) == 0) {
        DWORD t; RegQueryValueExW(k, L"SteamPath", 0, &t, (BYTE *)steam, &sz); RegCloseKey(k);
    }
    if (steam[0]) {
        for (wchar_t *c = steam; *c; c++) if (*c == L'/') *c = L'\\';
        wchar_t common[MAX_PATH]; swprintf(common, MAX_PATH, L"%ls\\steamapps\\common", steam);
        wchar_t pat[MAX_PATH + 4]; swprintf(pat, MAX_PATH + 4, L"%ls\\*", common);
        WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(pat, &fd);
        if (h != INVALID_HANDLE_VALUE) {
            do {
                if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || fd.cFileName[0] == L'.') continue;
                wchar_t dir[MAX_PATH]; swprintf(dir, MAX_PATH, L"%ls\\%ls", common, fd.cFileName);
                wchar_t p2[MAX_PATH + 4]; swprintf(p2, MAX_PATH + 4, L"%ls\\*.exe", dir);
                WIN32_FIND_DATAW f2; HANDLE h2 = FindFirstFileW(p2, &f2);
                if (h2 == INVALID_HANDLE_VALUE) continue;
                do {
                    wchar_t lo[MAX_PATH]; LowerCopy(lo, f2.cFileName, MAX_PATH);
                    if (wcsstr(lo, L"unins") || wcsstr(lo, L"crash") || wcsstr(lo, L"redist") || wcsstr(lo, L"setup") || wcsstr(lo, L"vcredist")) continue;
                    wchar_t full[MAX_PATH]; swprintf(full, MAX_PATH, L"%ls\\%ls", dir, f2.cFileName);
                    SetGpuPrefFor(full); count++;
                } while (FindNextFileW(h2, &f2) && count < 400);
                FindClose(h2);
            } while (FindNextFileW(h, &fd) && count < 400);
            FindClose(h);
        }
    }
    HKEY hg; /* every game the booster has already learned */
    if (RegOpenKeyExW(HKEY_CURRENT_USER, GKEY, 0, KEY_READ, &hg) == 0) {
        for (DWORD i = 0; i < 1000; i++) {
            wchar_t nm[200]; DWORD nl = 200;
            if (RegEnumKeyExW(hg, i, nm, &nl, NULL, NULL, NULL, NULL) != 0) break;
            wchar_t kp[300], path[MAX_PATH]; swprintf(kp, 300, GKEY L"\\%ls", nm);
            if (RegGetStr(HKEY_CURRENT_USER, kp, L"Path", path, MAX_PATH) && GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES) { SetGpuPrefFor(path); count++; }
        }
        RegCloseKey(hg);
    }
    if (count) Log(L_GPUPREF);
}

/* ---------- smart compression of finished games (Windows 10+ built-in compact.exe, XPRESS4K, fully reversible) ---------- */
static volatile LONG g_cmpStop = 0, g_cmpRunning = 0;
static void CancelCompress(void) {
    g_cmpStop = 1;
}
/* XPRESS4K via the Windows Overlay Filter API; returns number of failed files */
static int WofTree(const wchar_t *dir, int compress, int depth, int *count) {
    typedef HRESULT (WINAPI *Set_t)(HANDLE, ULONG, PVOID, ULONG);
    static Set_t set;
    if (!set) { HMODULE m = LoadLibraryW(L"wofutil.dll"); if (m) set = (Set_t)(void *)GetProcAddress(m, "WofSetFileDataLocation"); }
    if (compress && !set) return 1;
    wchar_t pat[MAX_PATH]; int bad = 0;
    if (depth > 16 || wcslen(dir) + 3 >= MAX_PATH) return 0;
    swprintf(pat, MAX_PATH, L"%ls\\*", dir);
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        if (compress && g_cmpStop) break;
        if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) continue;
        wchar_t p[MAX_PATH];
        if (swprintf(p, MAX_PATH, L"%ls\\%ls", dir, fd.cFileName) < 0 || wcslen(dir) + wcslen(fd.cFileName) + 2 >= MAX_PATH) continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) { bad += WofTree(p, compress, depth + 1, count); continue; }
        if (compress && !fd.nFileSizeHigh && fd.nFileSizeLow < 4096) continue;
        HANDLE f = CreateFileW(p, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
        if (f == INVALID_HANDLE_VALUE) { if (!compress) bad++; continue; }
        if (compress) {
            struct { ULONG ver, algorithm, flags; } info = { 1, 0 /* XPRESS4K */, 0 };
            if (SUCCEEDED(set(f, 2 /* WOF_PROVIDER_FILE */, &info, sizeof info))) (*count)++;
        } else {
            DWORD ret;
            if (DeviceIoControl(f, 0x90314 /* FSCTL_DELETE_EXTERNAL_BACKING */, NULL, 0, NULL, 0, &ret, NULL)) (*count)++;
            else { DWORD e = GetLastError(); if (e != 342 /* not backed */ && e != ERROR_INVALID_FUNCTION) bad++; }
        }
        CloseHandle(f);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return bad;
}
static void CompressGame(const wchar_t *root) {
    if (g_build < 10240 || !g_optCompress) return;
    int bs = 0; for (const wchar_t *c = root; *c; c++) if (*c == L'\\') bs++;
    wchar_t win[MAX_PATH]; GetWindowsDirectoryW(win, MAX_PATH);
    if (bs < 2 || _wcsnicmp(root, win, wcslen(win)) == 0 || wcsstr(root, L"\\Program Files\\Common") ) return;
    wchar_t vr[4] = { root[0], L':', L'\\', 0 }, fs[32] = L"";
    if (!GetVolumeInformationW(vr, NULL, 0, NULL, NULL, NULL, fs, 32) || _wcsicmp(fs, L"NTFS") != 0) return;
    if (RegGetDword(HKEY_CURRENT_USER, CKEY, root, 0) == 1) return;
    InterlockedIncrement(&g_cmpRunning);
    g_cmpStop = 0;
    if (!g_optCompress) { InterlockedDecrement(&g_cmpRunning); return; }
    RegSetDword(HKEY_CURRENT_USER, CKEY, root, 2); /* recorded before the first file, so Restore also finds a half-done game */
    Log(L_CMP_START);
    int count = 0;
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_IDLE);
    WofTree(root, 1, 0, &count);
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL);
    if (!g_cmpStop && count) {
        RegSetDword(HKEY_CURRENT_USER, CKEY, root, 1);
        Log(L_CMP_DONE);
    }
    InterlockedDecrement(&g_cmpRunning);
}
static DWORD WINAPI DecompressAll(LPVOID u) {
    (void)u;
    HKEY k; int restored = 0;
    while (g_cmpRunning > 0) Sleep(50); /* let a cancelled compression finish its current file */
    if (RegOpenKeyExW(HKEY_CURRENT_USER, CKEY, 0, KEY_READ | KEY_SET_VALUE, &k) != 0) return 0;
    for (DWORD i = 0;;) {
        wchar_t nm[MAX_PATH]; DWORD nl = MAX_PATH;
        if (RegEnumValueW(k, i, nm, &nl, NULL, NULL, NULL, NULL) != 0) break;
        wchar_t drive[4] = { nm[0], L':', L'\\', 0 };
        int gone = GetFileAttributesW(drive) != INVALID_FILE_ATTRIBUTES && GetFileAttributesW(nm) == INVALID_FILE_ATTRIBUTES
                   && GetLastError() != ERROR_ACCESS_DENIED;   /* game was deleted */
        int ok = gone;
        if (!gone) {
            int cnt = 0;
            ok = WofTree(nm, 0, 0, &cnt) == 0;
            if (ok) restored++;
        }
        if (!ok || RegDeleteValueW(k, nm) != 0) i++;   /* keep it for a retry, go to the next one */
    }
    RegCloseKey(k);
    if (restored) Log(L_DECMP);
    return (DWORD)restored;
}

/* ---------- learned-game helpers, anti-cheat guard, Deep config patcher, tuning ---------- */
static void ForEachLearned(void (*cb)(const wchar_t *, void *), void *ctx) {
    HKEY hg;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, GKEY, 0, KEY_READ, &hg) != 0) return;
    for (DWORD i = 0; i < 1000; i++) {
        wchar_t nm[200]; DWORD nl = 200;
        if (RegEnumKeyExW(hg, i, nm, &nl, NULL, NULL, NULL, NULL) != 0) break;
        wchar_t kp[300], path[MAX_PATH]; swprintf(kp, 300, GKEY L"\\%ls", nm);
        if (RegGetStr(HKEY_CURRENT_USER, kp, L"Path", path, MAX_PATH) && GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES) cb(path, ctx);
    }
    RegCloseKey(hg);
}

/* older versions did not record a half-done compression: find those games once, so resume and Restore cover them */
static int HasXpress4K(const wchar_t *dir, int depth, int *seen) {
    typedef HRESULT (WINAPI *Is_t)(LPCWSTR, PBOOL, PULONG, PVOID, PULONG);
    static Is_t is;
    if (!is) { HMODULE m = LoadLibraryW(L"wofutil.dll"); if (m) is = (Is_t)(void *)GetProcAddress(m, "WofIsExternalFile"); }
    wchar_t pat[MAX_PATH], p[MAX_PATH]; WIN32_FIND_DATAW fd; HANDLE h; int hit = 0;
    if (!is || depth > 6 || swprintf(pat, MAX_PATH, L"%ls\\*", dir) < 0 || (h = FindFirstFileW(pat, &fd)) == INVALID_HANDLE_VALUE) return 0;
    do {
        if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..") || (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) continue;
        if (swprintf(p, MAX_PATH, L"%ls\\%ls", dir, fd.cFileName) < 0) continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) hit = HasXpress4K(p, depth + 1, seen);
        else {
            BOOL ext = FALSE; ULONG prov = 0, info[3] = {0}, len = sizeof info; ++*seen;
            if (SUCCEEDED(is(p, &ext, &prov, info, &len)) && ext && prov == 2 && info[1] == 0) hit = 1;
        }
    } while (!hit && *seen < 20000 && FindNextFileW(h, &fd));
    FindClose(h);
    return hit;
}
static void GameRoot(const wchar_t *exe, wchar_t *root);
static void AdoptOne(const wchar_t *exe, void *ctx) {
    wchar_t root[MAX_PATH], win[MAX_PATH]; int bs = 0, seen = 0;
    GameRoot(exe, root); GetWindowsDirectoryW(win, MAX_PATH);
    for (const wchar_t *c = root; *c; c++) if (*c == L'\\') bs++;
    if (bs < 2 || !_wcsnicmp(root, win, wcslen(win)) || RegGetDword(HKEY_CURRENT_USER, CKEY, root, 0)) return;
    if (HasXpress4K(root, 0, &seen)) { RegSetDword(HKEY_CURRENT_USER, CKEY, root, 2); (*(int *)ctx)++; }
}
static void AdoptOldCompression(void) {
    int n = 0;
    if (g_build < 10240 || RegGetDword(HKEY_CURRENT_USER, REG_APP, L"Compress", 0xFFFFFFFF) == 0xFFFFFFFF) return; /* never used */
    if (RegGetDword(HKEY_CURRENT_USER, REG_APP, L"CmpAdopted", 0)) return;
    ForEachLearned(AdoptOne, &n);
    RegSetDword(HKEY_CURRENT_USER, REG_APP, L"CmpAdopted", 1);
    if (n && !g_optCompress) DecompressAll(NULL); /* compression is off: give the files back now */
}

#include "gamedb.h"

static int GameFlag(const wchar_t *exe, const wchar_t *v);
static int LocalNet(const wchar_t *dir, int depth) {
    static const wchar_t *lib[] = { L"eossdk*.dll", L"photon*.dll", L"*netcode*.dll", L"nakama*.dll", NULL };
    wchar_t pat[MAX_PATH]; WIN32_FIND_DATAW fd; HANDLE h;
    for (int i = 0; lib[i]; i++) if (AnyMatch(dir, lib[i])) return 1;
    if (depth >= 3 || swprintf(pat, MAX_PATH, L"%ls\\*", dir) < 0 || (h = FindFirstFileW(pat, &fd)) == INVALID_HANDLE_VALUE) return 0;
    int hit = 0, seen = 0;
    do {
        wchar_t sub[MAX_PATH];
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && !(fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) && fd.cFileName[0] != L'.' &&
            swprintf(sub, MAX_PATH, L"%ls\\%ls", dir, fd.cFileName) > 0) hit = LocalNet(sub, depth + 1);
    } while (!hit && ++seen < 200 && FindNextFileW(h, &fd));
    FindClose(h);
    return hit;
}
static void GameRoot(const wchar_t *exe, wchar_t *root);
static int HasAntiCheatNamed(const wchar_t *exe, wchar_t *which) {
    { wchar_t root[MAX_PATH]; GameRoot(exe, root);
      if (GameFlag(exe, L"WebOnline") || (wcslen(root) > 3 && LocalNet(root, 0))) { wcscpy(which, L"online game"); return 1; } }
    if (GameFlag(exe, L"Online")) { wcscpy(which, L"online game"); return 1; }
    wchar_t lo[MAX_PATH]; LowerCopy(lo, BaseName(exe), MAX_PATH);
    if (wcsstr(lo, L"fortnite")) { wcscpy(which, L"Easy Anti-Cheat"); return 1; }
    if (wcsstr(lo, L"tslgame")) { wcscpy(which, L"BattlEye"); return 1; }
    if (wcsstr(lo, L"valorant") || wcsstr(lo, L"vgc")) { wcscpy(which, L"Riot Vanguard"); return 1; }
    if (wcsstr(lo, L"cs2.exe") || wcsstr(lo, L"csgo.exe") || wcsstr(lo, L"dota2.exe") || wcsstr(lo, L"hl2.exe")) { wcscpy(which, L"VAC"); return 1; }
    static const wchar_t *ONLINE[] = { L"rainbowsix", L"r5apex", L"overwatch", L"cod.exe", L"warzone", L"modernwarfare", L"bf2042", L"bfv",
        L"robloxplayer", L"league of legends", L"rocketleague", L"destiny2", L"genshinimpact", L"starrail", L"zenlesszonezero",
        L"escapefromtarkov", L"thefinals", L"marvel-win64", L"deltaforce", L"pubg", NULL };
    for (int i = 0; ONLINE[i]; i++) if (wcsstr(lo, ONLINE[i])) { wcscpy(which, L"online game"); return 1; }
    if (DbOnline(lo)) { wcscpy(which, L"online game"); return 1; }
    wchar_t d[MAX_PATH]; wcsncpy(d, exe, MAX_PATH - 1); d[MAX_PATH - 1] = 0;
    static const struct { const wchar_t *pat; const wchar_t *name; } AC[] = {
        { L"EasyAntiCheat*", L"Easy Anti-Cheat" }, { L"BattlEye*", L"BattlEye" }, { L"BEService*", L"BattlEye" },
        { L"*AntiCheat*", L"anti-cheat" }, { L"XIGNCODE*", L"XIGNCODE3" }, { L"nProtect*", L"nProtect GameGuard" },
        { L"GameGuard*", L"GameGuard" }, { L"EAAntiCheat*", L"EA AntiCheat" }, { L"mhyprot*", L"mhyprot" }, { L"ACE-*", L"Anti-Cheat Expert" },
        { L"NeacSafe*", L"NEAC" }, { L"Randgrid*", L"Ricochet" }, { L"*FACEIT*", L"FACEIT AC" }, { L"PunkBuster*", L"PunkBuster" }, { NULL, NULL }
    };
    for (int up = 0; up < 6; up++) {
        wchar_t *s = wcsrchr(d, L'\\');
        if (!s || s - d < 3) break;
        *s = 0;
        if (Exists(d, L"vgc.exe")) { wcscpy(which, L"Riot Vanguard"); return 1; }
        for (int i = 0; AC[i].pat; i++) if (AnyMatch(d, AC[i].pat)) { wcscpy(which, AC[i].name); return 1; }
        for (int i = 0; i < g_nDbAc; i++) if (AnyMatch(d, g_dbAc[i])) { wcscpy(which, L"anti-cheat"); return 1; }
        if (up < 2) { /* anti-cheat folders often sit one level below */
            wchar_t pat[MAX_PATH + 4]; swprintf(pat, MAX_PATH + 4, L"%ls\\*", d);
            WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(pat, &fd); int hit = -1, seen = 0;
            if (h != INVALID_HANDLE_VALUE) {
                do {
                    if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || fd.cFileName[0] == L'.') continue;
                    wchar_t sub[MAX_PATH]; swprintf(sub, MAX_PATH, L"%ls\\%ls", d, fd.cFileName);
                    for (int i = 0; AC[i].pat && hit < 0; i++) if (AnyMatch(sub, AC[i].pat)) hit = i;
                } while (hit < 0 && ++seen < 64 && FindNextFileW(h, &fd));
                FindClose(h);
            }
            if (hit >= 0) { wcscpy(which, AC[hit].name); return 1; }
        }
    }
    which[0] = 0;
    return 0;
}
static int HasAntiCheat(const wchar_t *exe) { wchar_t w[64]; return HasAntiCheatNamed(exe, w); }
static struct { DWORD h; int prot; wchar_t name[64]; } g_pc[64];
static int g_npc = 0;
static int ProtectedCached(const wchar_t *exe, wchar_t *nameOut) {
    DWORD h = FnvW(exe);
    for (int i = 0; i < g_npc && i < 64; i++) if (g_pc[i].h == h) { if (nameOut) wcscpy(nameOut, g_pc[i].name); return g_pc[i].prot; }
    wchar_t w[64] = L""; int p = HasAntiCheatNamed(exe, w);
    int slot = g_npc < 64 ? g_npc++ : (int)(h % 64);
    g_pc[slot].h = h; g_pc[slot].prot = p; wcscpy(g_pc[slot].name, w);
    if (nameOut) wcscpy(nameOut, w);
    return p;
}

/* Unreal Engine: Engine.ini lives in %LOCALAPPDATA%\<Project>\Saved\Config\<Platform>\ */
static void UEProject(const wchar_t *exe, wchar_t *proj) {
    wchar_t lo[MAX_PATH]; proj[0] = 0;
    LowerCopy(lo, exe, MAX_PATH);
    wchar_t *b = wcsstr(lo, L"\\binaries\\win");
    if (b) {
        size_t pos = (size_t)(b - lo), st = pos;
        while (st > 0 && exe[st - 1] != L'\\') st--;
        size_t len = pos - st;
        if (len > 0 && len < 127) { wcsncpy(proj, exe + st, len); proj[len] = 0; }
    }
    if (!proj[0]) {
        wchar_t bl[MAX_PATH]; LowerCopy(bl, BaseName(exe), MAX_PATH);
        wchar_t *m = wcsstr(bl, L"-win64-shipping");
        if (!m) m = wcsstr(bl, L"-win32-shipping");
        if (m) { size_t len = (size_t)(m - bl); const wchar_t *bn = BaseName(exe); if (len > 0 && len < 127) { wcsncpy(proj, bn, len); proj[len] = 0; } }
    }
}
static int GameFlag(const wchar_t *exe, const wchar_t *name) { wchar_t k[300]; GameKey(exe, k); return (int)RegGetDword(HKEY_CURRENT_USER, k, name, 0); }
static int TierForLearned(const wchar_t *exe) { int t = g_tier - GameFlag(exe, L"Shift"); return t < 0 ? 0 : t; }
static int TierFor(const wchar_t *exe) {
    int t = TierForLearned(exe), ram = GameFlag(exe, L"WebRamMB"), year = GameFlag(exe, L"WebYear");
    if (GameFlag(exe, L"Shift")) return t; /* measured FPS always wins over store data */
    if (ram > 0 && (int)g_ramMB + 512 < ram) return 0;
    if (t == 1 && ram > 0 && year > 0 && year <= 2015 && (int)g_ramMB >= 2 * ram && g_best >= 0 && !g_gpu[g_best].integrated) return 2;
    return t;
}
static int ProvenOffline(const wchar_t *exe) { /* store says single-player, 3 clean runs, no network library, no anti-cheat */
    return GameFlag(exe, L"WebOk") && !GameFlag(exe, L"WebOnline") && GameFlag(exe, L"Offline") && GameFlag(exe, L"CleanRuns") >= 3 && !HasAntiCheat(exe);
}
typedef struct { const wchar_t *proj; int tier; } ProjTier;
static void ProjCb(const wchar_t *p, void *ctx) {
    ProjTier *q = (ProjTier *)ctx; wchar_t n[128]; UEProject(p, n);
    if (n[0] && !_wcsicmp(n, q->proj) && TierFor(p) < q->tier) q->tier = TierFor(p);
}
static int DeepPatchUE(const wchar_t *exe) {
    if (!g_optDeep || TierFor(exe) >= 2) return 0;
    wchar_t proj[128]; UEProject(exe, proj);
    if (!proj[0] || !_wcsicmp(proj, L"Engine")) return 0;
    if (GameFlag(exe, L"Online")) return 0;
    if (!ProvenOffline(exe)) return 0; /* unknown counts as online */
    wchar_t la[MAX_PATH];
    if (!GetEnvironmentVariableW(L"LOCALAPPDATA", la, MAX_PATH)) return 0;
    static const wchar_t *sub[] = { L"WindowsNoEditor", L"Windows", L"WindowsClient", NULL };
    for (int s = 0; sub[s]; s++) {
        wchar_t dir[MAX_PATH], p[MAX_PATH];
        swprintf(dir, MAX_PATH, L"%ls\\%ls\\Saved\\Config\\%ls", la, proj, sub[s]);
        DWORD at = GetFileAttributesW(dir);
        if (at == INVALID_FILE_ATTRIBUTES || !(at & FILE_ATTRIBUTE_DIRECTORY)) continue;
        swprintf(p, MAX_PATH, L"%ls\\Engine.ini", dir);
        g_ruleTier = TierFor(exe);
        return ApplyFileEx(p, F_INI, R_UE_DEEP, NR(R_UE_DEEP), 1) ? 1 : 0;
    }
    return 0;
}
static void DeepCb(const wchar_t *p, void *ctx) { *(int *)ctx += DeepPatchUE(p); }

static CRITICAL_SECTION g_csTune;
static void TuneGamesRaw(void) {
    if (B.active) return;
    int files = 0, deep = 0;
    wchar_t p[MAX_PATH];
    if (g_optTune) {
        for (int i = 0; i < NR(DEFS); i++) {
            if (ProcRunning(DEFS[i].exe)) continue;
            ExpandPath(DEFS[i].path, p);
            g_ruleTier = TierFor(DEFS[i].exe);
            if (ApplyFile(p, DEFS[i].fmt, DEFS[i].r, DEFS[i].n)) files++;
        }
        for (int i = 0; i < g_nDbDef; i++) { /* games added through ArasGames.json */
            if (ProcRunning(g_dbDef[i].exe)) continue;
            ExpandPath(g_dbDef[i].path, p);
            g_ruleTier = TierFor(g_dbDef[i].exe);
            if (ApplyFile(p, g_dbDef[i].fmt, g_dbDef[i].r, g_dbDef[i].n)) files++;
        }
        wchar_t la[MAX_PATH], pat[MAX_PATH + 8];
        if (GetEnvironmentVariableW(L"LOCALAPPDATA", la, MAX_PATH)) {
            static const wchar_t *sub[] = { L"WindowsNoEditor", L"Windows", L"WindowsClient", NULL };
            swprintf(pat, MAX_PATH + 8, L"%ls\\*", la);
            WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(pat, &fd);
            if (h != INVALID_HANDLE_VALUE) {
                do {
                    if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || fd.cFileName[0] == L'.') continue;
                    ProjTier q = { fd.cFileName, g_tier }; ForEachLearned(ProjCb, &q); g_ruleTier = q.tier;
                    for (int s = 0; sub[s]; s++) {
                        swprintf(p, MAX_PATH, L"%ls\\%ls\\Saved\\Config\\%ls\\GameUserSettings.ini", la, fd.cFileName, sub[s]);
                        if (GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES && ApplyFile(p, F_INI, R_UE, NR(R_UE))) files++;
                    }
                } while (FindNextFileW(h, &fd));
                FindClose(h);
            }
        }
        files += TuneUnity();
    }
    if (g_optDeep) ForEachLearned(DeepCb, &deep);
    InterlockedExchange(&g_tuned, g_tuned + files + deep);
    if (files) LogN(L_TUNED, files);
    if (deep) LogN(L_DEEP, deep);
}

static void TuneGames(void) { EnterCriticalSection(&g_csTune); TuneGamesRaw(); LeaveCriticalSection(&g_csTune); }
static void AddGameManually(void) {
    wchar_t f[MAX_PATH] = L"";
    OPENFILENAMEW o; memset(&o, 0, sizeof o);
    o.lStructSize = sizeof o; o.hwndOwner = g_hwnd;
    o.lpstrFilter = L"EXE\0*.exe\0\0"; o.lpstrFile = f; o.nMaxFile = MAX_PATH;
    o.lpstrTitle = T(M_PICK);
    o.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR | OFN_EXPLORER;
    if (!GetOpenFileNameW(&o)) return;
    wchar_t k[300]; GameKey(f, k);
    RecordGame(f, 1);
    RegSetDword(HKEY_CURRENT_USER, k, L"Manual", 1);
    SetGpuPrefFor(f);
    LogS(L_MANUAL, BaseName(f));
}

/* ---------- boost / unboost ---------- */
/* smart VRAM report: only on weak cards, and only after a game has twice quit right after start */
#define QUICK REG_APP L"\\QuickExits"
static int VramNeeded(void) { return RegGetDword(HKEY_CURRENT_USER, REG_APP, L"SpoofNeeded", 0) != 0; }
static int AntiCheatInstalled(void) {
    static const wchar_t *n[] = { L"vgk", L"vgc", L"EasyAntiCheat", L"EasyAntiCheat_EOS", L"BEService", L"FACEIT", L"PnkBstrA" };
    SC_HANDLE m = OpenSCManagerW(NULL, NULL, SC_MANAGER_CONNECT); int found = 0;
    if (!m) return 1;
    for (int i = 0; i < 7 && !found; i++) { SC_HANDLE s = OpenServiceW(m, n[i], SERVICE_QUERY_STATUS); if (s) { found = 1; CloseServiceHandle(s); } }
    CloseServiceHandle(m); return found;
}
static void SmartSpoof(void) { if (g_optSpoof && VramNeeded() && !AntiCheatInstalled()) SpoofOn(); else SpoofOff(); }
static void LearnExit(const wchar_t *exe, DWORD secs) {
    DWORD n = RegGetDword(HKEY_CURRENT_USER, QUICK, exe, 0);
    if (secs >= 45) { RegDelValue(HKEY_CURRENT_USER, QUICK, exe); return; }
    RegSetDword(HKEY_CURRENT_USER, QUICK, exe, ++n);
    if (n >= 2 && VramBudgetMB() < 3500) { RegSetDword(HKEY_CURRENT_USER, REG_APP, L"SpoofNeeded", 1); if (!g_optSpoof) Log(L_AI_VRAM); }
}
static DWORD WINAPI PreloadThread(LPVOID u) { DWORD r = PreloadRun(u); InterlockedExchange(&g_preBusy, 0); return r; }
static void FetchDxvk(void);
static int g_fwBad;
static void Boost(DWORD pid, HANDLE h, const wchar_t *exe, int score, int learned) {
    if (g_preBusy) { P.stop = 2; for (int i = 0; i < 30 && g_preBusy; i++) Sleep(100); }   /* let the old pre-cache thread leave */
    memset(&B, 0, sizeof B);
    B.active = 1; B.pid = pid; B.h = h; B.hwnd = GetForegroundWindow(); B.score = score; B.startTick = GetTickCount();
    wcsncpy(B.exe, exe, MAX_PATH - 1);
    wcsncpy(B.name, BaseName(exe), 79);
    GameRoot(exe, B.root);
    { wchar_t lo[80]; LowerCopy(lo, B.name, 80);
      B.launcherLike = wcsstr(lo, L"launcher") || wcsstr(lo, L"bootstrap") || wcsstr(lo, L"updater") || wcsstr(lo, L"setup") || wcsstr(lo, L"install"); }
    B.hdd = PathIsOnHdd(exe); /* judged by the drive the GAME is installed on */
    { wchar_t which[64]; B.protect = ProtectedCached(exe, which); if (B.protect) wcsncpy(B.protectName, which, 63); }
    CancelCompress();
    g_capPct = 100; g_tempC = -1; B.minCap = 100;

    { SYSTEM_POWER_STATUS ps; if (g_laptop && GetSystemPowerStatus(&ps) && ps.ACLineStatus == 0) Log(L_BATTERY);
      wchar_t dr[4] = { g_sysDrive, L':', L'\\', 0 }; ULARGE_INTEGER fr;
      if (GetDiskFreeSpaceExW(dr, &fr, NULL, NULL) && fr.QuadPart < (8ULL << 30)) LogN(L_LOWDISK, (int)(fr.QuadPart >> 30)); }
    if (!B.protect) TuneGameProcess(h); /* protected/online game: its process is left alone */
    PowerBoostOn();
    TimerOn();
    RefreshRateOn(B.hwnd);
    NotifyOff();
    LowerBackground();
    RecordGame(exe, learned);
    SetGpuPrefFor(exe);

    if (learned) LogS(L_LEARNEDNEW, B.name); else LogS(L_DETECTED, B.name);
    if (B.protect) {
        LogS(L_PROTECTED, B.protectName);
        { wchar_t xd[MAX_PATH]; ExeDir(exe, xd); if (DxvkInstalledFor(xd)) { RemoveDxvk(xd); if (DxvkInstalledFor(xd)) g_fwBad = 1; else Log(L_DXVK_OFF); } } /* locked now: removed when it closes */
        if (g_optSpoof) SpoofOff(); /* a HWID/registry mismatch is the one thing an anti-cheat might flag; play it safe while this game runs */
    } else if (g_optDxvk) {
        wchar_t xd[MAX_PATH]; ExeDir(exe, xd);
        if (DxvkInstalledFor(xd) && !ProvenOffline(exe)) RemoveDxvk(xd);
        if (g_optSpoof && !ProvenOffline(exe)) SpoofOff();
        if (DxvkInstalledFor(xd)) { B.dxvk = 1; g_fwBad = !NetBlockOn(exe); if (g_fwBad) Log(L_FW_BAD); } /* re-check and repair the block every launch */
        if (B.dxvk) {} /* installed in an earlier session: it is active for THIS run already */
        else {
            int d64 = 0, cls = ProvenOffline(exe) ? PeScanD3D(exe, &d64) : 0; /* only games proven offline */
            if (cls == 1 && !DxvkCached()) FetchDxvk();   /* used from a later launch */
            else if (cls == 1) {
                int r = InstallDxvk(xd, exe, d64);
                if (r > 0) LogS(L_DXVK_ON, B.name);       /* dlls just dropped in: takes effect from the NEXT launch */
                else if (r < 0) Log(L_DXVK_SKIP_OWN);
                else if (!EnsureDxvkCache()) Log(L_DXVK_NOTOOL);
            }
        }
    }
    if (B.nlow) LogN(L_LOWBG, B.nlow);
    if (g_nLearnedLowered) LogN(L_BGLEARN, g_nLearnedLowered);
    if (g_tier <= 1) {
        MEMORYSTATUSEX ms; ms.dwLength = sizeof ms; GlobalMemoryStatusEx(&ms);
        if (ms.ullAvailPhys * 100 / ms.ullTotalPhys < 40) {
            int n = TrimBackground();
            if (n) LogN(L_RAMFREED, n);
        }
    }
    StopServices();
    Log(L_SVCPAUSE); /* Search / Windows Update / Superfetch: paused for every drive type, not just HDD */
    if (B.hdd) {
        Log(L_HDDMODE);
        if (!InterlockedExchange(&g_preBusy, 1)) {
            wcscpy(P.exe, B.exe); wcscpy(P.root, B.root); P.stop = 0;
            B.preThread = CreateThread(NULL, 0, PreloadThread, NULL, 0, NULL);
            if (!B.preThread) InterlockedExchange(&g_preBusy, 0);
        }
    } else {
        Log(L_SSDMODE); /* SSD: no pre-caching, no RAM taken */
    }
    B.govThread = CreateThread(NULL, 0, GovThread, NULL, 0, NULL);
    StartFps(pid);
}

typedef struct { wchar_t root[MAX_PATH]; } PostArg;
static DWORD WINAPI PostGameThread(LPVOID a) {
    PostArg *pa = (PostArg *)a;
    Sleep(6000); /* let the game finish writing its own settings first */
    TuneGames();
    if (!B.active) CompressGame(pa->root);
    free(pa);
    return 0;
}

static volatile LONG g_quit;
#include "autotune.h"
#include "onlinelearn.h"

/* learns from the finished session; fully offline, rule based */
static void BrainLearn(const wchar_t *exe, DWORD secs, int hadFps) {
    wchar_t k[300]; GameKey(exe, k);
    if (!B.netSeen && secs < 180) return;   /* too short to judge */
    if (B.netSeen) {
        g_npc = 0; RegSetDword(HKEY_CURRENT_USER, k, L"CleanRuns", 0); RegSetDword(HKEY_CURRENT_USER, k, L"Offline", 0);
        if (!GameFlag(exe, L"Online")) Log(L_AI_ONLINE);
        RegSetDword(HKEY_CURRENT_USER, k, L"Online", 1);
        wchar_t xd[MAX_PATH]; ExeDir(exe, xd);
        if (DxvkInstalledFor(xd)) RemoveDxvk(xd);
    } else if (!B.protect && !GameFlag(exe, L"Online") && !GameFlag(exe, L"Offline")) {
        int c = GameFlag(exe, L"CleanRuns") + 1;
        RegSetDword(HKEY_CURRENT_USER, k, L"CleanRuns", c);
        if (c >= 3) { RegSetDword(HKEY_CURRENT_USER, k, L"Offline", 1); Log(L_AI_OFFLINE); }
    }
    if (B.minCap < 90) Log(L_AI_HEAT);
    if (!hadFps) return;
    int avg = (int)g_fpsAvg, low = (int)g_low1;
    int locked30 = avg >= 28 && avg <= 31 && low * 100 >= avg * 80; /* a steady 30 FPS cap is not a slow PC */
    int shift = GameFlag(exe, L"Shift");
    if (avg > 0 && avg < 45 && !locked30 && B.minCap >= 90 && g_tier - shift > 0) {
        RegSetDword(HKEY_CURRENT_USER, k, L"Shift", shift + 1); LogN(L_AI_LOWER, avg);
    } else if (low > 0 && low * 2 < avg) LogN(L_AI_STUTTER, low);
}

static void Unboost(void) {
    if (!B.active) return;
    wchar_t root[MAX_PATH], exe[MAX_PATH];
    wcscpy(root, B.root); wcscpy(exe, B.exe);
    DWORD secs = (GetTickCount() - B.startTick) / 1000;
    int exited = B.h && WaitForSingleObject(B.h, 0) == WAIT_OBJECT_0;
    P.stop = 1; B.stopGov = 1;
    if (B.preThread) { CloseHandle(B.preThread); B.preThread = NULL; }   /* it defragments on its own from here */
    if (B.govThread) { WaitForSingleObject(B.govThread, 30000); CloseHandle(B.govThread); B.govThread = NULL; }
    { LONG on = g_fpsOn; StopFps(); if (on) RecordPerf(exe, (int)g_fpsAvg, (int)g_low1); BrainLearn(exe, secs, on != 0);
      EnterCriticalSection(&g_csTune); AutoLearn(exe, secs, on != 0, exited); LeaveCriticalSection(&g_csTune); }
    if (g_fwBad) { wchar_t xd[MAX_PATH]; ExeDir(exe, xd); RemoveDxvk(xd); g_fwBad = 0; } /* cannot keep it offline: take DXVK out */
    RestoreBackground();
    RestartServices();
    TimerOff();
    RefreshRateOff();
    NotifyOn();
    PowerBoostOff();
    RecordPlaytime(exe, secs);
    if (!B.protect && (exited || secs >= 45)) LearnExit(exe, secs);
    SmartSpoof(); /* restore the opt-in spoof now that the protected game is closed */
    if (B.h) CloseHandle(B.h);
    B.active = 0; B.h = NULL; B.dxvk = 0;
    g_capPct = 100; g_tempC = -1;
    Log(L_CLOSED);
    PostArg *pa = (PostArg *)malloc(sizeof *pa);
    if (pa) { wcscpy(pa->root, root); HANDLE t = CreateThread(NULL, 0, PostGameThread, pa, 0, NULL); if (t) CloseHandle(t); else free(pa); }
}

/* ---------- game detection ---------- */
static const wchar_t *EXCL[] = {
    L"explorer.exe", L"chrome.exe", L"firefox.exe", L"msedge.exe", L"opera.exe", L"brave.exe", L"vivaldi.exe",
    L"vlc.exe", L"mpc-hc.exe", L"mpc-hc64.exe", L"potplayer.exe", L"potplayermini.exe", L"potplayermini64.exe",
    L"mpv.exe", L"wmplayer.exe", L"powerpnt.exe", L"winword.exe", L"excel.exe", L"code.exe", L"devenv.exe", L"taskmgr.exe",
    L"applicationframehost.exe", L"searchhost.exe", L"startmenuexperiencehost.exe", L"shellexperiencehost.exe", L"lockapp.exe",
    L"cmd.exe", L"conhost.exe", L"windowsterminal.exe", L"steam.exe", L"steamwebhelper.exe", L"epicgameslauncher.exe",
    L"battle.net.exe", L"riotclientservices.exe", L"riotclientux.exe", L"galaxyclient.exe", L"upc.exe", L"ubisoftconnect.exe",
    L"eadesktop.exe", L"origin.exe", L"teams.exe", L"slack.exe", L"zoom.exe", L"obs64.exe", L"obs32.exe", L"mstsc.exe",
    L"vmware.exe", L"virtualbox.exe", L"virtualboxvm.exe", L"photoshop.exe", L"illustrator.exe", L"afterfx.exe",
    L"premiere pro.exe", L"blender.exe", L"unity.exe", L"unrealeditor.exe", L"androidstudio64.exe", L"idea64.exe",
    L"discord.exe", L"spotify.exe", L"telegram.exe", L"whatsapp.exe", L"arasbooster.exe", L"arasgamebooster.exe",
    L"kmplayer.exe", L"kmplayer64.exe", L"gom.exe", L"kodi.exe", L"iexplore.exe", L"browser.exe", L"anydesk.exe", L"teamviewer.exe",
    L"vmware-vmx.exe", L"vmplayer.exe", L"resolve.exe", L"handbrake.exe", L"shotcut.exe", L"obs.exe", NULL
};
static const wchar_t *KNOWN[] = {
    L"gta5.exe", L"gtav.exe", L"csgo.exe", L"cs2.exe", L"dota2.exe", L"hl2.exe", L"valorant-win64-shipping.exe",
    L"fortniteclient-win64-shipping.exe", L"league of legends.exe", L"eldenring.exe", L"witcher3.exe", L"rdr2.exe",
    L"cyberpunk2077.exe", L"pubg.exe", L"tslgame.exe", L"r5apex.exe", L"overwatch.exe", L"minecraft.exe",
    L"gta_sa.exe", L"gta-vc.exe", L"gta3.exe", L"nfs.exe", L"fifa.exe", L"warzone.exe", L"robloxplayerbeta.exe",
    L"terraria.exe", L"stardewvalley.exe", L"skyrimse.exe", L"skyrim.exe", L"fallout4.exe", L"bf4.exe", L"bf1.exe",
    L"bfv.exe", L"bf2042.exe", L"modernwarfare.exe", L"cod.exe", L"rocketleague.exe", L"destiny2.exe", L"hogwartslegacy.exe",
    L"fh5.exe", L"forzahorizon5.exe", L"pes2021.exe", L"efootball.exe", L"mortalkombat11.exe", L"tekken7-win64-shipping.exe", NULL
};

static int IsFullscreen(HWND fg) {
    RECT r; GetWindowRect(fg, &r);
    HMONITOR m = MonitorFromWindow(fg, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi; mi.cbSize = sizeof mi;
    if (!GetMonitorInfoW(m, &mi)) return 0;
    return r.left <= mi.rcMonitor.left && r.top <= mi.rcMonitor.top && r.right >= mi.rcMonitor.right && r.bottom >= mi.rcMonitor.bottom;
}

/* Games of any year: does the exe reference a game-oriented graphics or input library? Reads the file only. */
static int UsesGameApi(const wchar_t *exe) {
    static DWORD last; static int lastR;
    DWORD id = FnvW(exe);
    if (id == last) return lastR;
    static const char *api[] = { "ddraw.dll", "d3d8.dll", "d3d9.dll", "d3dx9_", "dinput.dll", "dinput8.dll", "xinput", "glide2x.dll",
                                 "glide3x.dll", "sdl.dll", "sdl2.dll", "sdl3.dll", "opengl32.dll", "d3d12.dll", "vulkan-1.dll", NULL };
    FILE *f = _wfopen(exe, L"rb"); if (!f) return 0;
    static char b[65536 + 32]; size_t n, keep = 0; int found = 0, blocks = 0;
    while (!found && blocks++ < 1024 && (n = fread(b + keep, 1, 65536, f)) > 0) { /* first 64 MB */
        n += keep;
        for (size_t i = 0; i < n && !found; i++) {
            int c = b[i] | 32;
            if (c != 'd' && c != 'x' && c != 'g' && c != 's' && c != 'o' && c != 'v') continue;
            for (int k = 0; api[k]; k++) { size_t l = strlen(api[k]); if (i + l <= n && !_strnicmp(b + i, api[k], l)) { found = 1; break; } }
        }
        keep = n < 16 ? n : 16; memmove(b, b + n - keep, keep);
    }
    fclose(f);
    last = id; lastR = found;
    return found;
}

/* returns 1 = game, 0 = unknown, -1 = definitely not a game */
static int Classify(HWND fg, const wchar_t *exe, int *score) {
    const wchar_t *bn = BaseName(exe);
    *score = 0;
    if (InListI(EXCL, bn)) return -1;
    wchar_t win[MAX_PATH]; GetWindowsDirectoryW(win, MAX_PATH);
    if (_wcsnicmp(exe, win, wcslen(win)) == 0) return -1;
    wchar_t low[MAX_PATH]; LowerCopy(low, exe, MAX_PATH);
    if (wcsstr(low, L"\\microsoft office\\") || wcsstr(low, L"\\adobe\\") || wcsstr(low, L"\\jetbrains\\")) return -1;
    if (InListI(KNOWN, bn) || DbKnown(bn)) { *score = 10; return 1; }
    if (LearnedHas(exe)) { *score = 9; return 1; }
    if (_wcsicmp(bn, L"javaw.exe") == 0) {
        wchar_t t[256]; GetWindowTextW(fg, t, 256);
        if (wcsstr(t, L"Minecraft")) { *score = 8; return 1; }
        return 0;
    }
    int sc = ScoreCached(exe); *score = sc;
    if (sc >= 6) return 1;
    if (sc >= 3 && IsFullscreen(fg)) return 1;
    if (IsFullscreen(fg) && EngineUsesGameApi(exe)) return 1; /* old and indie games without any other clue */
    return 0;
}

static ULONGLONG ProcCpu(HANDLE h) {
    FILETIME c, e, k, u;
    if (!GetProcessTimes(h, &c, &e, &k, &u)) return 0;
    return (((ULONGLONG)k.dwHighDateTime << 32) | k.dwLowDateTime) + (((ULONGLONG)u.dwHighDateTime << 32) | u.dwLowDateTime);
}

static HANDLE OpenGame(DWORD pid) {
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_SET_INFORMATION | SYNCHRONIZE, FALSE, pid);
    return h ? h : OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE, FALSE, pid);
}
volatile LONG g_restoring = 0;
static void ScanForGame(void) {
    static struct { DWORD pid, t0; ULONGLONG cpu0; } cand;
    if (g_restoring) return;
    HWND fg = GetForegroundWindow();
    DWORD pid = 0;
    if (fg) GetWindowThreadProcessId(fg, &pid);
    if (B.active) {
        if (WaitForSingleObject(B.h, 0) == WAIT_OBJECT_0) { Unboost(); return; }
        if (!fg || fg == g_hwnd || fg == g_overlay || !pid || pid == GetCurrentProcessId()) return;
        if (pid == B.pid) { B.hwnd = fg; return; }
        if (GetTickCount() - B.startTick < 10000) return;
        HANDLE h = OpenGame(pid);
        if (!h) return;
        wchar_t exe[MAX_PATH]; DWORD n = MAX_PATH; int sc = 0;
        if (QueryFullProcessImageNameW(h, 0, exe, &n) && Classify(fg, exe, &sc) == 1 && (B.launcherLike || sc > B.score + 1)) {
            Unboost();
            Boost(pid, h, exe, sc, 0);
            return;
        }
        CloseHandle(h);
        return;
    }
    if (!fg || fg == g_hwnd || fg == g_overlay || !pid || pid == GetCurrentProcessId()) return;
    HANDLE h = OpenGame(pid);
    if (!h) return;
    wchar_t exe[MAX_PATH]; DWORD n = MAX_PATH; int sc = 0;
    if (QueryFullProcessImageNameW(h, 0, exe, &n)) {
        int c = Classify(fg, exe, &sc);
        if (c == 1) { Boost(pid, h, exe, sc, 0); return; }
        if (c == 0 && IsFullscreen(fg)) {
            /* learning: an unknown app that stays fullscreen and works hard for a minute is almost surely a game */
            DWORD now = GetTickCount();
            if (cand.pid != pid) { cand.pid = pid; cand.t0 = now; cand.cpu0 = ProcCpu(h); }
            else if (now - cand.t0 >= 60000) {
                ULONGLONG d = ProcCpu(h) - cand.cpu0, el = (ULONGLONG)(now - cand.t0) * 10000ULL;
                if (el && d * 100 / el >= 4) { cand.pid = 0; Boost(pid, h, exe, sc, 1); return; }
                cand.t0 = now; cand.cpu0 = ProcCpu(h);
            }
        } else if (cand.pid == pid) cand.pid = 0;
    }
    CloseHandle(h);
}

static CRITICAL_SECTION g_csBoost;
static DWORD WINAPI DbThread(LPVOID u) { (void)u; DbUpdate(); return 0; }
static DWORD WINAPI WatchThread(LPVOID u) {
    (void)u;
    while (!g_quit) {
        EnterCriticalSection(&g_csBoost);
        if (!g_quit) ScanForGame();
        LeaveCriticalSection(&g_csBoost);
        Sleep(1000);
    }
    return 0;
}
static void LockBoost(void) { /* UI thread: keep answering sent messages while waiting (display changes) */
    MSG m;
    while (!TryEnterCriticalSection(&g_csBoost)) { PeekMessageW(&m, NULL, 0, 0, PM_NOREMOVE | PM_QS_SENDMESSAGE); Sleep(20); }
}

static void CleanTemp(const wchar_t *dir, int depth, FILETIME *limit, ULONGLONG *freed) {
    wchar_t pat[MAX_PATH + 4]; swprintf(pat, MAX_PATH + 4, L"%ls\\*", dir);
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (fd.cFileName[0] == L'.' && (fd.cFileName[1] == 0 || (fd.cFileName[1] == L'.' && !fd.cFileName[2]))) continue;
        wchar_t full[MAX_PATH]; if (swprintf(full, MAX_PATH, L"%ls\\%ls", dir, fd.cFileName) < 0) continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (depth < 4) { CleanTemp(full, depth + 1, limit, freed); RemoveDirectoryW(full); }
        } else if (CompareFileTime(&fd.ftLastAccessTime, limit) < 0 && CompareFileTime(&fd.ftLastWriteTime, limit) < 0) {
            SetFileAttributesW(full, FILE_ATTRIBUTE_NORMAL);
            if (DeleteFileW(full)) *freed += ((ULONGLONG)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

static void BiggestExe(const wchar_t *dir, int depth, wchar_t *best, ULONGLONG *size) {
    wchar_t pat[MAX_PATH]; if (swprintf(pat, MAX_PATH, L"%ls\\*", dir) < 0) return;
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    int seen = 0;
    do {
        if (fd.cFileName[0] == L'.' || (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) continue;
        wchar_t p[MAX_PATH], lo[MAX_PATH]; if (swprintf(p, MAX_PATH, L"%ls\\%ls", dir, fd.cFileName) < 0) continue;
        wcscpy(lo, fd.cFileName); _wcslwr(lo);
        if (wcsstr(lo, L"redist") || wcsstr(lo, L"unins") || wcsstr(lo, L"setup") || wcsstr(lo, L"crash") || wcsstr(lo, L"launcher") || wcsstr(lo, L"anticheat")) continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) { if (depth < 3) BiggestExe(p, depth + 1, best, size); }
        else {
            const wchar_t *x = wcsrchr(lo, L'.'); ULONGLONG s = ((ULONGLONG)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
            if (x && !wcscmp(x, L".exe") && !InListI(EXCL, lo) && s > *size) { *size = s; wcscpy(best, p); }
        }
    } while (++seen < 600 && FindNextFileW(h, &fd));
    FindClose(h);
}
static void LearnFolder(const wchar_t *dir) {
    wchar_t exe[MAX_PATH] = L""; ULONGLONG size = 0; BiggestExe(dir, 0, exe, &size);
    if (!exe[0] || LearnedHas(exe)) return;
    wchar_t k[300]; GameKey(exe, k);
    RegSetStr(HKEY_CURRENT_USER, k, L"Path", exe);
    RegSetDword(HKEY_CURRENT_USER, k, L"Learned", 1);
}
/* value of a "key" "value" pair (VDF / JSON) as a path; returns where to continue */
static const char *QuotedPath(const char *s, const char *key, wchar_t *out) {
    const char *p = strstr(s, key); if (!p) return NULL;
    p = strchr(p + strlen(key), '"'); if (!p) return NULL;
    char v[600]; int n = 0;
    for (p++; *p && *p != '"' && n < 599; p++) { if (*p == '\\' && p[1]) p++; v[n++] = *p == '/' ? '\\' : *p; }
    v[n] = 0; out[0] = 0; MultiByteToWideChar(CP_UTF8, 0, v, -1, out, MAX_PATH);
    return p;
}
static void SteamLibrary(const wchar_t *lib) {
    wchar_t pat[MAX_PATH]; swprintf(pat, MAX_PATH, L"%ls\\steamapps\\common\\*", lib);
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || fd.cFileName[0] == L'.' || wcsstr(fd.cFileName, L"Steamworks") || wcsstr(fd.cFileName, L"wallpaper")) continue;
        wchar_t d[MAX_PATH]; swprintf(d, MAX_PATH, L"%ls\\steamapps\\common\\%ls", lib, fd.cFileName); LearnFolder(d);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}
static void ScanInstalledGames(void) {
    wchar_t steam[MAX_PATH], f[MAX_PATH], dir[MAX_PATH]; size_t len = 0;
    if (RegGetStr(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", L"SteamPath", steam, MAX_PATH)) {
        for (wchar_t *c = steam; *c; c++) if (*c == L'/') *c = L'\\';
        SteamLibrary(steam);
        swprintf(f, MAX_PATH, L"%ls\\steamapps\\libraryfolders.vdf", steam);
        char *b = ReadAll(f, &len);
        if (b) { for (const char *p = b; (p = QuotedPath(p, "\"path\"", dir)) != NULL; ) if (_wcsicmp(dir, steam)) SteamLibrary(dir); free(b); }
    }
    wchar_t pd[MAX_PATH], pat[MAX_PATH];
    if (!GetEnvironmentVariableW(L"ProgramData", pd, MAX_PATH)) return;
    swprintf(pat, MAX_PATH, L"%ls\\Epic\\EpicGamesLauncher\\Data\\Manifests\\*.item", pd);
    WIN32_FIND_DATAW fd; HANDLE h = FindFirstFileW(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        swprintf(f, MAX_PATH, L"%ls\\Epic\\EpicGamesLauncher\\Data\\Manifests\\%ls", pd, fd.cFileName);
        char *b = ReadAll(f, &len);
        if (b) { if (QuotedPath(b, "\"InstallLocation\"", dir) && dir[0]) LearnFolder(dir); free(b); }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

static void CountLearned(void) {
    HKEY k; DWORD n = 0;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, GKEY, 0, KEY_READ, &k) == 0) {
        RegQueryInfoKeyW(k, NULL, NULL, NULL, &n, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
        RegCloseKey(k);
    }
    g_learnedCount = (LONG)n;
}

static void SessionRecover(void) { /* a killed run left notifications off / services stopped */
    DWORD t = RegGetDword(HKEY_CURRENT_USER, RECOV, L"Toast", 0);
    if (t) { B.toastOrig = t - 1; B.toastSaved = 1; NotifyOn(); }
    for (int i = 0; i < 3; i++) B.svc[i] = RegGetDword(HKEY_CURRENT_USER, RECOV, SVCN[i], 0);
    RestartServices();
}
/* once, before the first system change; never turns System Protection on by itself */
static void MakeRestorePoint(void) {
    if (RegGetDword(HKEY_CURRENT_USER, REG_APP, L"RestorePoint", 0)) return;
    HMODULE m = LoadLibraryW(L"srclient.dll");
    typedef BOOL (WINAPI *SetRP)(PRESTOREPOINTINFOW, PSTATEMGRSTATUS);
    SetRP set = m ? (SetRP)GetProcAddress(m, "SRSetRestorePointW") : NULL;
    RESTOREPOINTINFOW i; STATEMGRSTATUS st; memset(&i, 0, sizeof i); memset(&st, 0, sizeof st);
    i.dwEventType = BEGIN_SYSTEM_CHANGE; i.dwRestorePtType = APPLICATION_INSTALL;
    wcscpy(i.szDescription, L"Aras Game Booster");
    if (set && set(&i, &st)) {
        i.dwEventType = END_SYSTEM_CHANGE; i.llSequenceNumber = st.llSequenceNumber;
        set(&i, &st);
        RegSetDword(HKEY_CURRENT_USER, REG_APP, L"RestorePoint", 1);
        Log(L_RP_OK);
    } else Log(L_RP_FAIL);
    if (m) FreeLibrary(m);
}
static DWORD WINAPI InitThread(LPVOID unused) {
    (void)unused;
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); /* never compete with a game that just started */
    ScanInstalledGames();
    AdoptOldCompression();
    CountLearned();
    { static wchar_t sd[8][MAX_PATH]; int n = ShaderDirs(sd, 8); ULONGLONG t = 0;
      for (int i = 0; i < n; i++) t += DirSize(sd[i], 0);
      g_shaderMB = (LONG)(t >> 20); }
    if (g_ngpu > 0 && g_best >= 0) LogS(L_BESTGPU, g_gpu[g_best].name);
    MakeRestorePoint();
    if (g_optReg) RegOptApply();
    SmartSpoof();
    SetGpuPrefs();
    TuneGames();

    if (g_sysHdd == 1) {
        FILETIME now, lim; GetSystemTimeAsFileTime(&now);
        ULARGE_INTEGER u; u.LowPart = now.dwLowDateTime; u.HighPart = now.dwHighDateTime;
        u.QuadPart -= 3ULL * 24 * 3600 * 10000000ULL;
        lim.dwLowDateTime = u.LowPart; lim.dwHighDateTime = u.HighPart;
        ULONGLONG freed = 0; wchar_t t[MAX_PATH]; GetTempPathW(MAX_PATH, t);
        size_t L = wcslen(t); if (L && t[L - 1] == L'\\') t[L - 1] = 0;
        CleanTemp(t, 0, &lim, &freed);
        LogN(L_TEMPCLEAN, (int)(freed >> 20));
    }
    Log(L_READY);
    InterlockedExchange(&g_ready, 1);
    return 0;
}

/* ---------- UI ---------- */
#define C_BG RGB(9, 13, 24)
#define C_CARD RGB(19, 27, 45)
#define C_LINE RGB(42, 56, 84)
#define C_TXT RGB(226, 232, 240)
#define C_MUT RGB(148, 163, 184)
#define C_ACC RGB(34, 211, 238)
#define C_OK RGB(34, 197, 94)
#define C_WARN RGB(250, 204, 21)

#define NTOG 8
static RECT g_tog[NTOG], g_pill[4];
static HFONT fOvBig, fOvSmall, fToggle, fSign, fTag, fBtn, fList;
static volatile LONG g_ovHidden = 0;
static const int PILL_LANG[4] = { 1, 0, 2, 3 };                       /* EN, FA, TR, AZ */
static const wchar_t *PILL_TXT[4] = { L"EN", L"FA", L"TR", L"AZ" };

static void Txt(HDC dc, HFONT f, COLORREF c, const wchar_t *s, int x, int y, int w, int h, int center) {
    RECT r = { x, y, x + w, y + h };
    SelectObject(dc, f); SetTextColor(dc, c);
    UINT fl = DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS;
    if (center) fl |= DT_CENTER;
    else if (g_lang == 0) fl |= DT_RIGHT | DT_RTLREADING;
    else fl |= DT_LEFT;
    DrawTextW(dc, s, -1, &r, fl);
}
static void Box(HDC dc, int x, int y, int w, int h, int r, COLORREF fill, COLORREF edge) {
    HBRUSH b = CreateSolidBrush(fill); HPEN p = CreatePen(PS_SOLID, 1, edge);
    HGDIOBJ ob = SelectObject(dc, b), op = SelectObject(dc, p);
    RoundRect(dc, x, y, x + w, y + h, r, r);
    SelectObject(dc, ob); SelectObject(dc, op); DeleteObject(b); DeleteObject(p);
}
static void Fill(HDC dc, int x, int y, int w, int h, COLORREF c) {
    RECT r = { x, y, x + w, y + h }; HBRUSH b = CreateSolidBrush(c); FillRect(dc, &r, b); DeleteObject(b);
}
static COLORREF Mix(COLORREF a, COLORREF b, int i, int n) {
    return RGB(GetRValue(a) + (GetRValue(b) - GetRValue(a)) * i / n, GetGValue(a) + (GetGValue(b) - GetGValue(a)) * i / n,
               GetBValue(a) + (GetBValue(b) - GetBValue(a)) * i / n);
}
static void Card(HDC dc, int x, int y, int w, int h) {
    Box(dc, x + 2, y + 3, w, h, 14, RGB(4, 7, 14), RGB(4, 7, 14)); /* soft shadow */
    Box(dc, x, y, w, h, 14, C_CARD, C_LINE);
    for (int i = 0; i < 48; i++) Fill(dc, x + 8 + (w - 16) * i / 48, y + 1, (w - 16) / 48 + 1, 2, Mix(C_ACC, C_CARD, i, 48));
    Fill(dc, g_lang == 0 ? x + w - 3 : x, y + 10, 3, 18, C_ACC); /* section accent */
}
static void Logo(HDC dc, int x, int y, int s) {
    HBRUSH b = CreateSolidBrush(RGB(15, 23, 42)); HPEN p = CreatePen(PS_SOLID, 3, C_ACC);
    HGDIOBJ ob = SelectObject(dc, b), op = SelectObject(dc, p);
    RoundRect(dc, x, y, x + s, y + s, s / 4, s / 4);
    SelectObject(dc, ob); SelectObject(dc, op); DeleteObject(b); DeleteObject(p);
    HFONT f = CreateFontW(-(s * 3 / 4), 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    SelectObject(dc, f); SetTextColor(dc, C_ACC); SetBkMode(dc, TRANSPARENT);
    RECT r = { x, y - 2, x + s, y + s - 2 };
    DrawTextW(dc, L"A", -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    DeleteObject(f);
    POINT tri[3] = { { x + s - 4, y + s - 4 }, { x + s - 4, y + s - s / 3 }, { x + s - s / 3, y + s - 4 } };
    HBRUSH gb = CreateSolidBrush(C_OK); HPEN gp = CreatePen(PS_SOLID, 1, C_OK);
    ob = SelectObject(dc, gb); op = SelectObject(dc, gp);
    Polygon(dc, tri, 3);
    SelectObject(dc, ob); SelectObject(dc, op); DeleteObject(gb); DeleteObject(gp);
}
static void DrawToggle(HDC dc, int idx, int x, int y, int cw, int on, int msg) {
    int rtl = g_lang == 0, bx = rtl ? x + cw - 34 : x;
    Box(dc, bx, y + 3, 34, 18, 18, on ? C_OK : RGB(44, 56, 80), on ? C_OK : RGB(80, 96, 128));
    int kx = on ? bx + 18 : bx + 2;
    Box(dc, kx, y + 5, 14, 14, 14, on ? RGB(255, 255, 255) : C_MUT, on ? RGB(255, 255, 255) : C_MUT);
    Txt(dc, fToggle, on ? C_TXT : C_MUT, T(msg), rtl ? x : x + 44, y, cw - 44, 24, 0);
    SetRect(&g_tog[idx], x, y, x + cw, y + 24);
}
static void Ring(HDC dc, int cx, int cy, int r, int fps, int on) {
    HPEN p = CreatePen(PS_SOLID, 7, C_LINE); HGDIOBJ op = SelectObject(dc, p), ob = SelectObject(dc, GetStockObject(NULL_BRUSH));
    Ellipse(dc, cx - r, cy - r, cx + r, cy + r);
    SelectObject(dc, op); DeleteObject(p);
    if (on && fps > 0) {
        float sweep = 360.0f * (fps > 144 ? 144 : fps) / 144.0f;
        p = CreatePen(PS_SOLID, 7, fps >= 55 ? C_OK : (fps >= 30 ? C_WARN : RGB(248, 113, 113)));
        op = SelectObject(dc, p);
        MoveToEx(dc, cx, cy - r, NULL); AngleArc(dc, cx, cy, r, 90.0f, -sweep);
        SelectObject(dc, op); DeleteObject(p);
    }
    SelectObject(dc, ob);
}

static void DrawSparkline(HDC dc, int x, int y, int w, int h) {
    static LONG hist[FPSHIST_N]; int n;
    EnterCriticalSection(&g_cs);
    n = (int)g_fpsHistCount;
    for (int i = 0; i < n; i++) hist[i] = g_fpsHist[((g_fpsHistHead - n + i) % FPSHIST_N + FPSHIST_N) % FPSHIST_N];
    LeaveCriticalSection(&g_cs);
    if (n < 2) return;
    LONG mn = hist[0], mx = hist[0];
    for (int i = 1; i < n; i++) { if (hist[i] < mn) mn = hist[i]; if (hist[i] > mx) mx = hist[i]; }
    if (mx == mn) mx = mn + 1;
    HPEN pen = CreatePen(PS_SOLID, 2, C_ACC);
    HGDIOBJ op = SelectObject(dc, pen);
    POINT pts[FPSHIST_N];
    for (int i = 0; i < n; i++) {
        pts[i].x = x + (n > 1 ? (i * w) / (n - 1) : 0);
        pts[i].y = y + h - (int)(((hist[i] - mn) * (LONGLONG)h) / (mx - mn));
    }
    Polyline(dc, pts, n);
    SelectObject(dc, op); DeleteObject(pen);
}

/* VirusTotal link: the hash is computed from the running exe, so it always matches this exact build */
static const RECT g_vt = { 20, 642, 170, 672 };
static const RECT g_vtHelp = { 174, 648, 196, 670 };
static void ShowVtHelp(HWND owner) {
    static const wchar_t *msg[] = {
        L"اگه آنتی‌ویروسی یکی دو مورد رو هشدار داد، معمولاً به این دلیله: برنامه چند ابزار شناخته‌شده (PresentMon برای FPS، PawnIO برای دما) را داخل خودش دارد و اولویت پردازش، رجیستری و درایور گرافیک را تغییر می‌دهد — کارهایی که بعضی آنتی‌ویروس‌ها آن‌ها را فقط به‌خاطر شکل انجامشان، نه خرابی واقعی، مشکوک علامت می‌زنند. کد منبع کامل همراه برنامه است و قابل بررسی است.",
        L"If a security vendor flags one or two items, it's usually because the program bundles a few well-known tools (PresentMon for FPS, PawnIO for temperature) and changes process priority, the registry, and the graphics driver — actions some antivirus engines mark as suspicious just by their shape, not real harm. Full source code ships alongside the program for review.",
        L"Birkaç güvenlik yazılımı uyarı verirse, genellikle programın birkaç bilinen aracı (FPS için PresentMon, sıcaklık için PawnIO) içermesinden ve işlem önceliği, kayıt defteri ile grafik sürücüsünü değiştirmesinden kaynaklanır — bazı antivirüsler bunu sadece şekli yüzünden şüpheli işaretler. Tam kaynak kod incelenebilir.",
        L"Bəzi antivirus proqramları xəbərdarlıq verirsə, bunun səbəbi adətən proqramın bir neçə tanınmış aləti (FPS üçün PresentMon, temperatur üçün PawnIO) daxilində daşıması və proses prioritetini, registry-ni və qrafik drayverini dəyişməsidir — bəzi antiviruslar bunu yalnız forma görə şübhəli sayır. Tam mənbə kodu yoxlama üçün proqramla birlikdədir." };
    MessageBoxW(owner, msg[g_lang], L"VirusTotal — Aras Developer", MB_ICONINFORMATION | (g_lang == 0 ? MB_RTLREADING | MB_RIGHT : 0));
}
static int SelfSha256(wchar_t *hex) {
    wchar_t p[MAX_PATH]; BYTE buf[65536], d[32]; DWORD n, len = 32; HCRYPTPROV cp = 0; HCRYPTHASH h = 0; int ok = 0;
    if (!GetModuleFileNameW(NULL, p, MAX_PATH)) return 0;
    HANDLE f = CreateFileW(p, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL); if (f == INVALID_HANDLE_VALUE) return 0;
    if (CryptAcquireContextW(&cp, NULL, NULL, PROV_RSA_AES, CRYPT_VERIFYCONTEXT) && CryptCreateHash(cp, CALG_SHA_256, 0, 0, &h)) {
        BOOL r; ok = 1;
        while ((r = ReadFile(f, buf, sizeof buf, &n, NULL)) && n) if (!CryptHashData(h, buf, n, 0)) { ok = 0; break; }
        ok = ok && r && CryptGetHashParam(h, HP_HASHVAL, d, &len, 0);
        if (ok) for (int i = 0; i < 32; i++) swprintf(hex + 2 * i, 3, L"%02x", d[i]);
    }
    if (h) CryptDestroyHash(h);
    if (cp) CryptReleaseContext(cp, 0);
    CloseHandle(f); return ok;
}
static void ShowVirusTotal(HWND owner) {
    static const wchar_t *ask[] = {
        L"اثر انگشت (SHA-256) همین نسخهٔ برنامه:\n\n%ls\n\nصفحهٔ نتیجهٔ اسکن آن در VirusTotal باز شود؟",
        L"SHA-256 of this exact program file:\n\n%ls\n\nOpen its VirusTotal scan page?",
        L"Bu program dosyasının SHA-256 değeri:\n\n%ls\n\nVirusTotal tarama sayfası açılsın mı?",
        L"Bu proqram faylının SHA-256 dəyəri:\n\n%ls\n\nVirusTotal skan səhifəsi açılsın?" };
    wchar_t hex[65], msg[400], url[140];
    if (!SelfSha256(hex)) return;
    swprintf(msg, 400, ask[g_lang], hex);
    if (MessageBoxW(owner, msg, L"VirusTotal — Aras Developer", MB_YESNO | MB_ICONINFORMATION | (g_lang == 0 ? MB_RTLREADING | MB_RIGHT : 0)) != IDYES) return;
    swprintf(url, 140, L"https://www.virustotal.com/gui/file/%ls", hex);
    ShellExecuteW(NULL, L"open", L"explorer.exe", url, NULL, SW_SHOWNORMAL); /* the browser opens without admin rights */
}
static void Paint(HDC hdc) {
    RECT rc; GetClientRect(g_hwnd, &rc);
    HDC dc = CreateCompatibleDC(hdc);
    HBITMAP bm = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
    HGDIOBJ obm = SelectObject(dc, bm);
    HBRUSH bg = CreateSolidBrush(C_BG); FillRect(dc, &rc, bg); DeleteObject(bg);
    SetGraphicsMode(dc, GM_ADVANCED);
    XFORM xf = { g_s, 0, 0, g_s, 0, 0 }; SetWorldTransform(dc, &xf); /* everything below is in 760x680 design units */
    SetBkMode(dc, TRANSPARENT);
    int W = APPW;
    for (int i = 0; i < 72; i++) Fill(dc, 0, i, W, 1, Mix(RGB(20, 36, 66), C_BG, i, 72));
    for (int i = 0; i < 76; i++) Fill(dc, i * 10, 72, 10, 2, Mix(C_ACC, C_OK, i, 76));
    wchar_t s[360];
    int lx = g_lang == 0 ? 32 : 200; /* left column x inside the status card (FPS number sits on the other side) */

    /* header: logo + title, language pills on the opposite side */
    Logo(dc, g_lang == 0 ? W - 72 : 20, 10, 52);
    int hx = g_lang == 0 ? 330 : 86;
    Txt(dc, fTitle, RGB(248, 250, 252), L"Aras Game Booster", hx, 6, W - 420, 36, 0);
    Txt(dc, fNorm, C_ACC, L"Aras Developer", hx, 42, W - 420, 22, 0);
    for (int i = 0; i < 4; i++) {
        int px = g_lang == 0 ? 20 + i * 48 : W - 20 - 44 - (3 - i) * 48;
        SetRect(&g_pill[i], px, 22, px + 44, 46);
        int cur = (PILL_LANG[i] == g_lang);
        Box(dc, px, 22, 44, 24, 24, cur ? C_ACC : C_CARD, cur ? C_ACC : C_LINE);
        Txt(dc, fSign, cur ? C_BG : C_TXT, PILL_TXT[i], px, 22, 44, 24, 1);
    }

    /* status + fps */
    Card(dc, 16, 80, W - 32, 128);
    int active = B.active;
    if (!g_ready) swprintf(s, 360, L"%ls", T(M_ANALYZING));
    else if (active) swprintf(s, 360, L"%ls %ls", T(M_BOOST_ACTIVE), B.name);
    else swprintf(s, 360, L"%ls", T(M_WAITING));
    Box(dc, g_lang == 0 ? W - 42 : 32, 90, 10, 10, 10, active ? C_OK : C_WARN, active ? C_OK : C_WARN);
    Txt(dc, fBold, active ? C_OK : C_WARN, s, g_lang == 0 ? 32 : 50, 83, W - 82, 24, 0);

    DWORD now = GetTickCount();
    int fpsShow = (g_fpsOn && now - g_fpsLast < 3000) ? (int)g_fps : 0;
    wchar_t fs[64];
    if (active && g_fpsOn) swprintf(fs, 64, L"%d", fpsShow); else wcscpy(fs, L"--");
    int cx = g_lang == 0 ? W - 100 : 100;
    Ring(dc, cx, 148, 39, fpsShow, active && g_fpsOn);
    Txt(dc, fBig, C_TXT, fs, cx - 36, 124, 72, 36, 1);
    Txt(dc, fTag, C_MUT, L"FPS", cx - 36, 159, 72, 14, 1);
    int tw = W - 260;
    if (active && g_fpsOn) { swprintf(s, 360, L"%ls %d", T(M_AVG), (int)g_fpsAvg); Txt(dc, fNorm, C_MUT, s, lx, 110, tw, 20, 0); }
    else if (active) Txt(dc, fNorm, C_MUT, T(M_ATTACH), lx, 110, tw, 20, 0);
    swprintf(s, 360, L"%ls %ls", T(M_TIER), g_tier == 0 ? T(M_TIER_LOW) : (g_tier == 1 ? T(M_TIER_MID) : T(M_TIER_HIGH)));
    Txt(dc, fNorm, C_TXT, s, lx, 130, tw, 20, 0);
    if (active && B.protect) Txt(dc, fSmall, C_WARN, T(M_PROTECTED), lx, 150, tw, 18, 0);
    else if (active && B.dxvk) Txt(dc, fSmall, C_OK, T(M_DXVK_ON), lx, 150, tw, 18, 0);
    else if (active && g_ovHidden && g_optOverlay) Txt(dc, fSmall, C_WARN, T(M_OV_HIDDEN), lx, 150, tw, 18, 0);
    else { swprintf(s, 360, L"%ls %d", T(M_LEARNED), (int)g_learnedCount); Txt(dc, fNorm, C_MUT, s, lx, 150, tw, 20, 0); }
    if (active && g_fpsOn && g_low1 > 0) { swprintf(s, 360, L"%ls %d FPS", T(M_LOW1), (int)g_low1); Txt(dc, fNorm, C_MUT, s, lx, 170, tw, 18, 0); }
    if (active && g_fpsOn) DrawSparkline(dc, lx, 190, W - 232, 13);

    /* hardware */
    Card(dc, 16, 214, W - 32, 150);
    Txt(dc, fBold, C_ACC, T(M_HW_TITLE), 32, 217, W - 64, 22, 0);
    int y = 240;
    swprintf(s, 360, L"CPU: %ls  (%d %ls)   |   RAM: %.1f GB", g_cpu, g_cores, T(M_CORES), g_ramMB / 1024.0);
    Txt(dc, fNorm, C_TXT, s, 32, y, W - 64, 20, 0); y += 20;
    if (g_ngpu == 0) { Txt(dc, fNorm, C_TXT, L"GPU: ?", 32, y, W - 64, 20, 0); y += 20; }
    for (int i = 0; i < g_ngpu && i < 2; i++) {
        swprintf(s, 360, L"GPU: %ls  (%lu MB)%ls", g_gpu[i].name, (unsigned long)g_gpu[i].vramMB, (i == g_best && g_ngpu > 1) ? T(M_AUTOSEL) : L"");
        Txt(dc, fNorm, i == g_best ? C_OK : C_MUT, s, 32, y, W - 64, 20, 0); y += 20;
    }
    swprintf(s, 360, L"%ls %lc: %ls", T(M_SYSDRV), g_sysDrive, g_sysHdd == 1 ? T(M_HDD_ON) : (g_sysHdd == 0 ? T(M_SSD_OK) : T(M_DRV_UNK)));
    Txt(dc, fNorm, g_sysHdd == 1 ? C_WARN : C_TXT, s, 32, y, W - 64, 20, 0); y += 20;
    wchar_t ts[48];
    if (g_tempC > 0) swprintf(ts, 48, L"%ls%d\u00b0C", g_tempExact ? L"" : L"~", (int)g_tempC); else if (g_gpuTempC > 0) swprintf(ts, 48, L"GPU %d\u00b0C", (int)g_gpuTempC); else wcscpy(ts, T(M_NOSENSOR));
    if (active) swprintf(s, 360, L"%ls %ls   |   %ls %d%%   |   %ls %d%%", T(M_L_TEMP), ts, T(M_L_LIMIT), (int)g_capPct, T(M_L_LOAD), (int)g_load);
    else swprintf(s, 360, L"%ls", T(M_GUARD_IDLE));
    Txt(dc, fNorm, (g_capPct < 100 && active) ? C_WARN : C_TXT, s, 32, y, W - 64, 20, 0); y += 20;
    swprintf(s, 360, L"%ls %d %ls", T(M_SHADER), (int)g_shaderMB, T(M_MB_SAFE));
    Txt(dc, fNorm, C_MUT, s, 32, y, W - 64, 20, 0);

    /* options */
    Card(dc, 16, 370, W - 32, 172);
    Txt(dc, fBold, C_ACC, T(M_OPT_TITLE), g_lang == 0 ? W - 32 - 200 : 32, 374, 200, 24, 0);
    int cw = (W - 32 - 48) / 2;
    static const int msgs[NTOG] = { M_T_OVERLAY, M_T_TUNE, M_T_DEEP, M_T_REG, M_T_SPOOF, M_T_DXVK, M_T_COMPRESS, M_T_AUTOSTART };
    const int vals[NTOG] = { g_optOverlay, g_optTune, g_optDeep, g_optReg, g_optSpoof, g_optDxvk, g_optCompress, g_optAutostart };
    for (int i = 0; i < NTOG; i++) {
        int col = i < 4 ? 0 : 1, row = i < 4 ? i : i - 4; /* NTOG=8: two even 4-row columns */
        int x = g_lang == 0 ? W - 32 - cw - col * (cw + 16) : 32 + col * (cw + 16);
        DrawToggle(dc, i, x, 434 + row * 26, cw, vals[i], msgs[i]);
    }

    /* log */
    Card(dc, 16, 548, W - 32, 88);
    Txt(dc, fBold, C_ACC, T(M_LOG_TITLE), 32, 550, W - 64, 22, 0);
    EnterCriticalSection(&g_cs);
    int ly = 572;
    for (int i = LOGMAX - 1, shown = 0; i >= 0 && shown < 3; i--) {
        if (g_log[i].id <= 0) continue;
        wchar_t body[520], line[530];
        if (g_log[i].s[0]) swprintf(body, 520, T(g_log[i].id - 1), g_log[i].s);
        else swprintf(body, 520, T(g_log[i].id - 1), g_log[i].n, g_log[i].n2);
        swprintf(line, 530, L"\u2022 %ls", body);
        Txt(dc, fSmall, shown == 0 ? C_TXT : C_MUT, line, 32, ly, W - 64, 20, 0);
        ly += 20; /* newest first */ shown++;
    }
    LeaveCriticalSection(&g_cs);

    /* signature: small and readable */
    Txt(dc, fSign, RGB(176, 190, 210), L"Aras Developer", 0, 640, W, 18, 1);
    Txt(dc, fTag, C_ACC, L"FOR ALL GAMERS AROUND THE WORLD", 0, 659, W, 15, 1);
    { static const wchar_t *vt[] = { L"بررسی در VirusTotal", L"Check on VirusTotal", L"VirusTotal'da incele", L"VirusTotal-da yoxla" };
      Txt(dc, fTag, C_ACC, vt[g_lang], g_vt.left, g_vt.top, g_vt.right - g_vt.left, g_vt.bottom - g_vt.top, 1);
      Txt(dc, fTag, C_MUT, L"؟", g_vtHelp.left, g_vtHelp.top, g_vtHelp.right - g_vtHelp.left, g_vtHelp.bottom - g_vtHelp.top, 1); }

    ModifyWorldTransform(dc, NULL, MWT_IDENTITY);
    BitBlt(hdc, 0, 0, rc.right, rc.bottom, dc, 0, 0, SRCCOPY);
    SelectObject(dc, obm); DeleteObject(bm); DeleteDC(dc);
}

static HFONT MkFont(int h, int w) {
    return CreateFontW(-h, 0, 0, 0, w, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
}

static HWND g_btnTemp;
static void Layout(void) {
    RECT rc; GetClientRect(g_hwnd, &rc);
    int W = rc.right;
    SetWindowTextW(g_btnAdd, T(M_BTN_ADD));
    SetWindowTextW(g_btnRestore, T(M_BTN_RESTORE));
    SetWindowTextW(g_btnList, T(M_BTN_LIST));
    (void)W;
    int half = (APPW - 80) / 3;
    SetWindowTextW(g_btnTemp, TEMP_BTN[g_lang]);
    MoveWindow(g_btnTemp, SC(48 + 2 * half), SC(402), SC(half), SC(26), TRUE);
    InvalidateRect(g_btnTemp, NULL, FALSE);
    MoveWindow(g_btnList, SC(32), SC(402), SC(half), SC(26), TRUE);
    MoveWindow(g_btnComp, SC(40 + half), SC(402), SC(half), SC(26), TRUE);
    if (g_lang == 0) {
        MoveWindow(g_btnAdd, SC(32), SC(372), SC(190), SC(26), TRUE);
        MoveWindow(g_btnRestore, SC(230), SC(372), SC(230), SC(26), TRUE);
    } else {
        MoveWindow(g_btnRestore, SC(APPW - 262), SC(372), SC(230), SC(26), TRUE);
        MoveWindow(g_btnAdd, SC(APPW - 460), SC(372), SC(190), SC(26), TRUE);
    }
    InvalidateRect(g_btnAdd, NULL, FALSE); InvalidateRect(g_btnList, NULL, FALSE);
    InvalidateRect(g_btnRestore, NULL, FALSE); InvalidateRect(g_btnComp, NULL, FALSE);
}

static void DrawButton(const DRAWITEMSTRUCT *d) {
    int down = (d->itemState & ODS_SELECTED) != 0, danger = d->CtlID == ID_RESTORE;
    COLORREF edge = danger ? RGB(248, 113, 113) : C_ACC;
    wchar_t t[80]; GetWindowTextW(d->hwndItem, t, 80);
    RECT r = d->rcItem;
    Fill(d->hDC, 0, 0, r.right, r.bottom, C_CARD);
    Box(d->hDC, 0, 0, r.right, r.bottom, SD(10), down ? edge : RGB(27, 39, 64), edge);
    Fill(d->hDC, SD(8), 1, r.right - SD(16), SD(2), Mix(edge, C_CARD, 1, 3));
    SelectObject(d->hDC, fBtn); SetBkMode(d->hDC, TRANSPARENT); SetTextColor(d->hDC, down ? C_BG : C_TXT);
    DrawTextW(d->hDC, t, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE | (g_lang == 0 ? DT_RTLREADING : 0));
}

/* ---------- in-game FPS overlay: click-through, only while the game is in front, never over exclusive fullscreen ---------- */
#define OVW 200
#define OVH 56
static LRESULT CALLBACK OvProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_PAINT) {
        PAINTSTRUCT ps; HDC hdc = BeginPaint(h, &ps);
        RECT rc; GetClientRect(h, &rc);
        HDC dc = CreateCompatibleDC(hdc);
        HBITMAP bm = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
        HGDIOBJ obm = SelectObject(dc, bm);
        HBRUSH bg = CreateSolidBrush(RGB(0, 0, 0)); FillRect(dc, &rc, bg); DeleteObject(bg);
        SetBkMode(dc, TRANSPARENT);
        int fps = (int)g_fps;
        COLORREF c = fps >= 55 ? RGB(80, 255, 120) : (fps >= 30 ? RGB(255, 220, 60) : RGB(255, 90, 90));
        wchar_t t1[40], t2[80];
        swprintf(t1, 40, L"%d FPS", fps);
        if (g_tempC <= 0 && g_gpuTempC > 0) swprintf(t2, 80, L"avg %d  |  GPU %d\u00b0C", (int)g_fpsAvg, (int)g_gpuTempC);
        else if (g_tempC > 0) swprintf(t2, 80, L"avg %d  |  CPU %ls%d\u00b0C", (int)g_fpsAvg, g_tempExact ? L"" : L"~", (int)g_tempC);
        else swprintf(t2, 80, L"avg %d  |  ARAS", (int)g_fpsAvg);
        SelectObject(dc, fOvBig);
        SetTextColor(dc, RGB(2, 2, 2)); TextOutW(dc, SD(3), SD(3), t1, (int)wcslen(t1));
        SetTextColor(dc, c); TextOutW(dc, SD(2), SD(2), t1, (int)wcslen(t1));
        SelectObject(dc, fOvSmall);
        SetTextColor(dc, RGB(2, 2, 2)); TextOutW(dc, SD(3), SD(35), t2, (int)wcslen(t2));
        SetTextColor(dc, RGB(220, 230, 240)); TextOutW(dc, SD(2), SD(34), t2, (int)wcslen(t2));
        BitBlt(hdc, 0, 0, rc.right, rc.bottom, dc, 0, 0, SRCCOPY);
        SelectObject(dc, obm); DeleteObject(bm); DeleteDC(dc);
        EndPaint(h, &ps);
        return 0;
    }
    if (m == WM_ERASEBKGND) return 1;
    if (m == WM_NCHITTEST) return HTTRANSPARENT;
    if (m == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
    return DefWindowProcW(h, m, w, l);
}
static int IsExclusiveFs(void) {
    QUERY_USER_NOTIFICATION_STATE st;
    return SHQueryUserNotificationState(&st) == S_OK && st == QUNS_RUNNING_D3D_FULL_SCREEN;
}
static HMONITOR g_otherMon;
static BOOL CALLBACK OtherMon(HMONITOR m, HDC d, LPRECT r, LPARAM game) { (void)d; (void)r; if (m != (HMONITOR)game) { g_otherMon = m; return FALSE; } return TRUE; }
static void UpdateOverlay(void) {
    static int lastX = -9999, lastY = -9999;
    if (!g_overlay) return;
    DWORD now = GetTickCount();
    int want = g_optOverlay && B.active && g_fpsOn && now - g_fpsLast < 3000 && B.hwnd && IsWindow(B.hwnd);
    if (want) {
        DWORD pid = 0; HWND fg = GetForegroundWindow();
        if (fg) GetWindowThreadProcessId(fg, &pid);
        if (pid != B.pid) want = 0;
    }
    HMONITOR mon = NULL; g_ovHidden = 0;
    if (want) {
        mon = MonitorFromWindow(B.hwnd, MONITOR_DEFAULTTONEAREST);
        if (IsExclusiveFs() || !g_overlaySafe) { /* a window on top would knock the game out of fullscreen */
            g_otherMon = NULL; EnumDisplayMonitors(NULL, NULL, OtherMon, (LPARAM)mon);
            if (g_otherMon) mon = g_otherMon; else { want = 0; g_ovHidden = 1; }
        }
    }
    if (!want) { if (IsWindowVisible(g_overlay)) ShowWindow(g_overlay, SW_HIDE); lastX = -9999; return; }
    MONITORINFO mi; mi.cbSize = sizeof mi;
    if (!GetMonitorInfoW(mon, &mi)) return;
    int x = mi.rcMonitor.left + SD(16), y = mi.rcMonitor.top + SD(16);
    if (!IsWindowVisible(g_overlay) || x != lastX || y != lastY) {
        SetWindowPos(g_overlay, HWND_TOPMOST, x, y, SD(OVW), SD(OVH), SWP_NOACTIVATE | SWP_SHOWWINDOW);
        lastX = x; lastY = y;
    }
    InvalidateRect(g_overlay, NULL, FALSE);
}

/* ---------- option actions (run off the UI thread) ---------- */
enum { ACT_TUNE = 1, ACT_REG_ON, ACT_REG_OFF, ACT_SPOOF_ON, ACT_SPOOF_OFF, ACT_AUTOSTART_ON, ACT_AUTOSTART_OFF, ACT_UNCOMPRESS, ACT_DXVK_OFF };
static void XmlEscape(const wchar_t *s, wchar_t *o, int max) {
    wchar_t *end = o + max - 6;
    for (; *s && o < end; s++) {
        const wchar_t *r = *s == L'&' ? L"&amp;" : *s == L'<' ? L"&lt;" : *s == L'>' ? L"&gt;" : NULL;
        if (r) { wcscpy(o, r); o += wcslen(r); } else *o++ = *s;
    }
    *o = 0;
}
static void CreateAutostart(const wchar_t *exe) {
    wchar_t esc[MAX_PATH * 5], xml[MAX_PATH], cmd[MAX_PATH + 100];
    XmlEscape(exe, esc, MAX_PATH * 5);
    PmPath(xml, 0); wcscpy(wcsrchr(xml, L'\\') + 1, L"task.xml");   /* admin-only folder */
    wchar_t user[256] = L"", dom[256] = L"";
    GetEnvironmentVariableW(L"USERNAME", user, 256); GetEnvironmentVariableW(L"USERDOMAIN", dom, 256);
    wchar_t xu[1300], xd[1300]; XmlEscape(user, xu, 1300); XmlEscape(dom, xd, 1300);   /* names may contain & */
    FILE *f = _wfopen(xml, L"wb"); if (!f) return;
    static wchar_t doc[4096];
    int n = swprintf(doc, 4096, L"\xFEFF<?xml version=\"1.0\" encoding=\"UTF-16\"?>\r\n"
        L"<Task version=\"1.2\" xmlns=\"http://schemas.microsoft.com/windows/2004/02/mit/task\">"
        L"<Triggers><LogonTrigger><UserId>%ls\\%ls</UserId></LogonTrigger></Triggers>"
        L"<Principals><Principal><UserId>%ls\\%ls</UserId><LogonType>InteractiveToken</LogonType><RunLevel>HighestAvailable</RunLevel></Principal></Principals>"
        L"<Settings><DisallowStartIfOnBatteries>false</DisallowStartIfOnBatteries><StopIfGoingOnBatteries>false</StopIfGoingOnBatteries>"
        L"<ExecutionTimeLimit>PT0S</ExecutionTimeLimit><Priority>4</Priority><MultipleInstancesPolicy>IgnoreNew</MultipleInstancesPolicy></Settings>"
        L"<Actions><Exec><Command>%ls</Command><Arguments>--min</Arguments></Exec></Actions></Task>", xd, xu, xd, xu, esc);
    if (n > 0) fwrite(doc, 2, n, f);
    fclose(f);
    swprintf(cmd, MAX_PATH + 100, L"schtasks.exe /Create /TN ArasGameBooster /F /XML \"%ls\"", xml);
    if (RunHiddenWait(cmd, 0, 15000) == 0) RegSetDword(HKEY_CURRENT_USER, REG_APP, L"TaskVer", 3), RegSetStr(HKEY_CURRENT_USER, REG_APP, L"TaskPath", exe);
    DeleteFileW(xml);
}
static DWORD WINAPI ActionRun(LPVOID a) {
    wchar_t exe[MAX_PATH], cmd[1024];
    switch ((int)(INT_PTR)a) {
    case ACT_TUNE: TuneGames(); break;
    case ACT_REG_ON: RegOptApply(); break;
    case ACT_REG_OFF: RegRestoreAll(2); break;
    case ACT_SPOOF_ON: SmartSpoof(); break;
    case ACT_SPOOF_OFF: SpoofOff(); break;
    case ACT_AUTOSTART_ON:
        GetModuleFileNameW(NULL, exe, MAX_PATH);
        CreateAutostart(exe);
        break;
    case ACT_AUTOSTART_OFF: RunHidden(L"schtasks.exe /Delete /TN ArasGameBooster /F", 0, 15000, NULL); break;
    case ACT_UNCOMPRESS: DecompressAll(NULL); break;
    case ACT_DXVK_OFF: if (RemoveAllDxvkLeftovers()) Log(L_DXVK_OFF); break;
    }
    return 0;
}
static DWORD WINAPI ActionThread(LPVOID a) { DWORD r = ActionRun(a); InterlockedDecrement(&g_busy); return r; }
static void RunAction(int a) { InterlockedIncrement(&g_busy); HANDLE t = CreateThread(NULL, 0, ActionThread, (LPVOID)(INT_PTR)a, 0, NULL); if (t) CloseHandle(t); else InterlockedDecrement(&g_busy); }

static volatile LONG g_fetching;
static DWORD WINAPI FetchThread(LPVOID u) {
    (void)u;
    if (!EnsureDxvkCache()) Log(L_DXVK_NOTOOL);
    InterlockedExchange(&g_fetching, 0); return 0;
}
static void FetchDxvk(void) {
    if (InterlockedExchange(&g_fetching, 1)) return;
    HANDLE t = CreateThread(NULL, 0, FetchThread, NULL, 0, NULL);
    if (t) CloseHandle(t); else InterlockedExchange(&g_fetching, 0);
}
static DWORD WINAPI RestoreThread(LPVOID u) { /* puts back EVERYTHING the program changed */
    (void)u;
    EnterCriticalSection(&g_csBoost); Unboost(); LeaveCriticalSection(&g_csBoost);
    CompanionRemoveAll();
    PioRestore();
    EnterCriticalSection(&g_csTune);
    AutoRevert(NULL);
    int n = RestoreAll();            /* game config files (+ created ones removed) and Unity registry values */
    n += RegRestoreAll(0);           /* registry, driver keys, scaling, VRAM spoof, Game DVR */
    n += RevertGpuPrefs();           /* per-game GPU preferences added by the booster */
    n += RemoveAllDxvkLeftovers();    /* every DXVK install this booster ever made, plus their firewall rules */
    { HKEY dk; DWORD left = 0; if (RegOpenKeyExW(HKEY_CURRENT_USER, DXVK_DB, 0, KEY_READ, &dk) == 0) { RegQueryInfoKeyW(dk, 0, 0, 0, 0, 0, 0, &left, 0, 0, 0, 0); RegCloseKey(dk); }
      if (!left) n += RemoveAllNetBlockLeftovers(); }
    CancelCompress();
    RegDelValue(HKEY_CURRENT_USER, REG_APP, L"SpoofNeeded");
    { wchar_t tmp[MAX_PATH], pm[MAX_PATH]; GetTempPathW(MAX_PATH, tmp);
      swprintf(pm, MAX_PATH, L"%lsArasFPS_101.exe", tmp); DeleteFileW(pm);
      swprintf(pm, MAX_PATH, L"%lsArasFPS_102.exe", tmp); DeleteFileW(pm);
      PmPath(pm, 101); DeleteFileW(pm); PmPath(pm, 102); DeleteFileW(pm); } /* the cached PresentMon helper ExtractPM() leaves in %TEMP% */
    if (g_optAutostart) RunHidden(L"schtasks.exe /Delete /TN ArasGameBooster /F", 0, 15000, NULL);
    g_optTune = g_optDeep = g_optReg = g_optSpoof = g_optDxvk = g_optCompress = g_optAutostart = 0;
    SaveOption(L"AutoTune", 0); SaveOption(L"Deep", 0); SaveOption(L"RegOpt", 0);
    SaveOption(L"Spoof", 0); SaveOption(L"Dxvk", 0); SaveOption(L"Compress", 0); SaveOption(L"Autostart", 0);
    DecompressAll(NULL);
    LeaveCriticalSection(&g_csTune);
    LogN(L_RESTORED, n);
    InterlockedExchange(&g_restoring, 0);
    InterlockedDecrement(&g_busy);
    return 0;
}

static void OnToggle(int i) {
    switch (i) {
    case 0: g_optOverlay = !g_optOverlay; SaveOption(L"Overlay", g_optOverlay); break;
    case 1: g_optTune = !g_optTune; SaveOption(L"AutoTune", g_optTune); if (g_optTune) RunAction(ACT_TUNE); break;
    case 2: g_optDeep = !g_optDeep; SaveOption(L"Deep", g_optDeep); if (g_optDeep) RunAction(ACT_TUNE); break;
    case 3: g_optReg = !g_optReg; SaveOption(L"RegOpt", g_optReg); RunAction(g_optReg ? ACT_REG_ON : ACT_REG_OFF); break;
    case 4: g_optSpoof = !g_optSpoof; SaveOption(L"Spoof", g_optSpoof); RunAction(g_optSpoof ? ACT_SPOOF_ON : ACT_SPOOF_OFF); break;
    case 5:
        g_optDxvk = !g_optDxvk; SaveOption(L"Dxvk", g_optDxvk);
        if (!g_optDxvk) RunAction(ACT_DXVK_OFF); /* applying it back on is opportunistic: the next game it fits gets it */
        break;
    case 6:
        g_optCompress = !g_optCompress; SaveOption(L"Compress", g_optCompress);
        if (!g_optCompress) { CancelCompress(); RunAction(ACT_UNCOMPRESS); }
        break;
    case 7: g_optAutostart = !g_optAutostart; SaveOption(L"Autostart", g_optAutostart); RunAction(g_optAutostart ? ACT_AUTOSTART_ON : ACT_AUTOSTART_OFF); break;
    }
    UpdateOverlay();
    InvalidateRect(g_hwnd, NULL, FALSE);
}

/* ---------- learned-games list window: a view/management tool only; it changes nothing about how boosting works ---------- */
static HWND g_gamesWnd, g_lbGames, g_btnGwRemove, g_btnGwClose;
static wchar_t g_gameKeys[1000][64]; static int g_nGameKeys = 0;

static void PopulateGamesList(void) {
    SendMessageW(g_lbGames, LB_RESETCONTENT, 0, 0);
    g_nGameKeys = 0;
    HKEY hg;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, GKEY, 0, KEY_READ, &hg) == 0) {
        for (DWORD i = 0; i < 1000; i++) {
            wchar_t nm[64]; DWORD nl = 64;
            if (RegEnumKeyExW(hg, i, nm, &nl, NULL, NULL, NULL, NULL) != 0) break;
            wchar_t kp[300]; swprintf(kp, 300, GKEY L"\\%ls", nm);
            wchar_t path[MAX_PATH] = L"", when[40] = L"", name[80] = L"?";
            RegGetStr(HKEY_CURRENT_USER, kp, L"Path", path, MAX_PATH);
            RegGetStr(HKEY_CURRENT_USER, kp, L"LastSeen", when, 40);
            if (path[0]) wcsncpy(name, BaseName(path), 79);
            DWORD runs = RegGetDword(HKEY_CURRENT_USER, kp, L"Runs", 0);
            DWORD secs = RegGetDword(HKEY_CURRENT_USER, kp, L"Seconds", 0);
            DWORD avg = RegGetDword(HKEY_CURRENT_USER, kp, L"LastAvgFps", 0);
            DWORD best = RegGetDword(HKEY_CURRENT_USER, kp, L"BestAvgFps", 0);
            DWORD low1 = RegGetDword(HKEY_CURRENT_USER, kp, L"LastLow1Fps", 0);
            wchar_t root[MAX_PATH] = L""; int dxvk = 0, cmp = 0;
            if (path[0]) {
                GameRoot(path, root);
                { wchar_t xd[MAX_PATH]; ExeDir(path, xd); dxvk = DxvkInstalledFor(xd); }
                cmp = RegGetDword(HKEY_CURRENT_USER, CKEY, root, 0) == 1;
            }
            wchar_t line[320];
            if (avg > 0) swprintf(line, 320, L"%-28ls  %lu %ls  %lu min  FPS %lu/1%%%lu best%lu%ls%ls  %ls",
                     name, (unsigned long)runs, T(M_GW_RUNS), (unsigned long)(secs / 60), (unsigned long)avg, (unsigned long)low1,
                     (unsigned long)best, dxvk ? L"  DXVK" : L"", cmp ? L"  ZIP" : L"", when);
            else swprintf(line, 320, L"%-28ls  %lu %ls  %lu min%ls%ls  %ls",
                     name, (unsigned long)runs, T(M_GW_RUNS), (unsigned long)(secs / 60), dxvk ? L"  DXVK" : L"", cmp ? L"  ZIP" : L"", when);
            SendMessageW(g_lbGames, LB_ADDSTRING, 0, (LPARAM)line);
            if (g_nGameKeys < 1000) wcscpy(g_gameKeys[g_nGameKeys++], nm);
        }
        RegCloseKey(hg);
    }
    if (g_nGameKeys == 0) SendMessageW(g_lbGames, LB_ADDSTRING, 0, (LPARAM)T(M_GW_NONE));
}

static LRESULT CALLBACK GamesWndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CREATE:
        g_lbGames = CreateWindowW(L"LISTBOX", NULL, WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY | LBS_HASSTRINGS, SD(10), SD(10), SD(700), SD(300), h, (HMENU)500, NULL, NULL);
        g_btnGwRemove = CreateWindowW(L"BUTTON", T(M_GW_REMOVE), WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, SD(10), SD(318), SD(150), SD(28), h, (HMENU)501, NULL, NULL);
        g_btnGwClose = CreateWindowW(L"BUTTON", T(M_GW_CLOSE), WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, SD(560), SD(318), SD(150), SD(28), h, (HMENU)502, NULL, NULL);
        SendMessageW(g_lbGames, WM_SETFONT, (WPARAM)fList, TRUE);
        SendMessageW(g_btnGwRemove, WM_SETFONT, (WPARAM)fNorm, TRUE);
        SendMessageW(g_btnGwClose, WM_SETFONT, (WPARAM)fNorm, TRUE);
        PopulateGamesList();
        return 0;
    case WM_COMMAND:
        if (LOWORD(w) == 501) {
            int sel = (int)SendMessageW(g_lbGames, LB_GETCURSEL, 0, 0);
            if (sel >= 0 && sel < g_nGameKeys) {
                wchar_t kp[300]; swprintf(kp, 300, GKEY L"\\%ls", g_gameKeys[sel]);
                RegDeleteKeyW(HKEY_CURRENT_USER, kp);
                CountLearned();
                PopulateGamesList();
            }
        } else if (LOWORD(w) == 502) DestroyWindow(h);
        return 0;
    case WM_CLOSE: DestroyWindow(h); return 0;
    case WM_DRAWITEM: DrawButton((DRAWITEMSTRUCT *)l); return TRUE;
    case WM_CTLCOLORLISTBOX: {
        static HBRUSH lb; if (!lb) lb = CreateSolidBrush(C_CARD);
        SetTextColor((HDC)w, C_TXT); SetBkColor((HDC)w, C_CARD); return (LRESULT)lb; }
    case WM_DESTROY: g_gamesWnd = NULL; return 0;
    case WM_ERASEBKGND: { RECT rc; GetClientRect(h, &rc); HBRUSH b = CreateSolidBrush(C_BG); FillRect((HDC)w, &rc, b); DeleteObject(b); return 1; }
    }
    return DefWindowProcW(h, m, w, l);
}
static void OpenGamesWindow(void) {
    if (g_gamesWnd) { SetForegroundWindow(g_gamesWnd); return; }
    WNDCLASSW gc; memset(&gc, 0, sizeof gc);
    gc.lpfnWndProc = GamesWndProc; gc.hInstance = GetModuleHandleW(NULL); gc.lpszClassName = L"ArasGamesWnd";
    gc.hCursor = LoadCursorW(NULL, IDC_ARROW); gc.hbrBackground = NULL;
    RegisterClassW(&gc); /* harmless if already registered from an earlier open/close cycle */
    RECT r = { 0, 0, SD(720), SD(360) };
    AdjustWindowRect(&r, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU, FALSE);
    g_gamesWnd = CreateWindowW(L"ArasGamesWnd", T(M_GW_TITLE), WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
                              CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, g_hwnd, NULL, GetModuleHandleW(NULL), NULL);
    ShowWindow(g_gamesWnd, SW_SHOW);
}

int CompanionIsGame(const wchar_t *exe) { return LearnedHas(exe) && !RegGetDword(HKEY_CURRENT_USER, REG_APP L"\\NetBlocks", exe, 0); }
int CompanionProtected(const wchar_t *exe) { wchar_t which[64]; (void)which; return !ProvenOffline(exe); }
static LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CREATE:
        g_hwnd = h;
        g_btnAdd = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, h, (HMENU)ID_ADD, NULL, NULL);
        g_btnList = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, h, (HMENU)ID_LIST, NULL, NULL);
        g_btnRestore = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, h, (HMENU)ID_RESTORE, NULL, NULL);
        g_btnComp = CreateWindowW(L"BUTTON", L"VRAM Companion", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, h, (HMENU)9001, NULL, NULL);
        SendMessageW(g_btnComp, WM_SETFONT, (WPARAM)fBtn, TRUE);
        g_btnTemp = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, h, (HMENU)9002, NULL, NULL);
        SendMessageW(g_btnTemp, WM_SETFONT, (WPARAM)fBtn, TRUE);
        SendMessageW(g_btnAdd, WM_SETFONT, (WPARAM)fBtn, TRUE);
        SendMessageW(g_btnList, WM_SETFONT, (WPARAM)fBtn, TRUE);
        SendMessageW(g_btnRestore, WM_SETFONT, (WPARAM)fBtn, TRUE);
        SetTimer(h, 1, 500, NULL);
        SetTimer(h, 2, 1000, NULL);
        RegisterHotKey(h, 1, MOD_CONTROL | MOD_ALT, 'F');
        return 0;
    case WM_SIZE:
        if (g_btnAdd) Layout();
        return 0;
    case WM_COMMAND:
        if (LOWORD(w) == ID_ADD) { AddGameManually(); InvalidateRect(h, NULL, FALSE); }
        else if (LOWORD(w) == 9001) CompanionShow();
        else if (LOWORD(w) == 9002 && !g_restoring && !InterlockedExchange(&g_pioBusy, 1)) {
            InterlockedIncrement(&g_busy);
            HANDLE t = CreateThread(NULL, 0, PioEnable, NULL, 0, NULL);
            if (t) CloseHandle(t); else { InterlockedExchange(&g_pioBusy, 0); InterlockedDecrement(&g_busy); }
        }
        else if (LOWORD(w) == ID_LIST) OpenGamesWindow();
        else if (LOWORD(w) == ID_RESTORE) {
            if (MessageBoxW(h, T(M_CONFIRM), L"Aras Game Booster — Aras Developer", MB_YESNO | MB_ICONQUESTION) == IDYES) {
                if (InterlockedExchange(&g_restoring, 1)) return 0;
                RegSetDword(HKEY_CURRENT_USER, REG_APP, L"CompanionOff", 1);
                InterlockedIncrement(&g_busy);
                HANDLE t = CreateThread(NULL, 0, RestoreThread, NULL, 0, NULL); if (t) CloseHandle(t);
            }
        }
        return 0;
    case WM_DRAWITEM: DrawButton((DRAWITEMSTRUCT *)l); return TRUE;
    case WM_HOTKEY:
        OnToggle(0);
        return 0;
    case WM_LBUTTONDOWN: {
        POINT pt = { (LONG)((short)LOWORD(l) / g_s), (LONG)((short)HIWORD(l) / g_s) };
        for (int i = 0; i < 4; i++) if (PtInRect(&g_pill[i], pt)) {
            g_lang = PILL_LANG[i]; SaveOption(L"Lang", g_lang); Layout(); InvalidateRect(h, NULL, FALSE); return 0;
        }
        if (PtInRect(&g_vtHelp, pt)) { ShowVtHelp(h); return 0; }
        if (PtInRect(&g_vt, pt)) { ShowVirusTotal(h); return 0; }
        for (int i = 0; i < NTOG; i++) if (PtInRect(&g_tog[i], pt)) { OnToggle(i); break; }
        return 0; }
    case WM_SETCURSOR: {
        POINT pt; GetCursorPos(&pt); ScreenToClient(h, &pt); pt.x = (LONG)(pt.x / g_s); pt.y = (LONG)(pt.y / g_s);
        if ((HWND)w == h && (PtInRect(&g_vt, pt) || PtInRect(&g_vtHelp, pt))) { SetCursor(LoadCursor(NULL, IDC_HAND)); return TRUE; }
        break; }
    case WM_TIMER:
        UpdateOverlay();
        InvalidateRect(h, NULL, FALSE);
        return 0;
    case WM_ENDSESSION: if (w) { LockBoost(); g_quit = 1; Unboost(); LeaveCriticalSection(&g_csBoost); RegRestoreAll(1); } return 0;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); Paint(dc); EndPaint(h, &ps); return 0;
    }
    case WM_DESTROY:
        UnregisterHotKey(h, 1);
        CancelCompress();
        LockBoost(); g_quit = 1; Unboost(); LeaveCriticalSection(&g_csBoost);
        if (g_overlay) DestroyWindow(g_overlay);
        RegRestoreAll(1); /* the VRAM spoof only lives while the booster runs */
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

int WINAPI wWinMain(HINSTANCE hi, HINSTANCE hp, LPWSTR cmd, int show) {
    (void)hp;
    if (cmd && wcsstr(cmd, L"--min")) show = SW_SHOWMINNOACTIVE;
    int cli = CompanionCli();
    if (cli >= 0) return cli;
    HANDLE mtx = CreateMutexW(NULL, TRUE, L"Aras.GameBooster.Single");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND old = FindWindowW(L"ArasBoosterWnd", NULL);
        if (old) { ShowWindow(old, SW_RESTORE); SetForegroundWindow(old); }
        return 0;
    }
    InitializeCriticalSection(&g_cs);
    InitializeCriticalSection(&g_csTune);
    InitializeCriticalSection(&g_csFrame);
    InitializeCriticalSection(&g_csReg);
    InitializeCriticalSection(&g_csBoost);
    DbLoadAll();
    HMODULE nt = GetModuleHandleW(L"ntdll");
    pNtSetInfo = (NtSetInfoProc_t)GetProcAddress(nt, "NtSetInformationProcess");
    pNtQTR = (NtQTR_t)GetProcAddress(nt, "NtQueryTimerResolution");
    pNtSTR = (NtSTR_t)GetProcAddress(nt, "NtSetTimerResolution");
    pSetProcInfo = (SetProcInfo_t)GetProcAddress(GetModuleHandleW(L"kernel32"), "SetProcessInformation");
    EnablePriv(SE_INC_BASE_PRIORITY_NAME);
    memset(&B, 0, sizeof B);
    RegRestoreAll(1); /* a spoofed VRAM value left by a crashed run must not be read as the real one */
    LoadOptions();
    if (RegGetDword(HKEY_CURRENT_USER, REG_APP, L"Autostart", 0xFFFFFFFF) == 0xFFFFFFFF) {   /* first run: start with Windows */
        g_optAutostart = 1; SaveOption(L"Autostart", 1); RunAction(ACT_AUTOSTART_ON);
    } else if (g_optAutostart) {   /* old task format, or the exe was moved: register it again */
        wchar_t me[MAX_PATH], was[MAX_PATH]; GetModuleFileNameW(NULL, me, MAX_PATH);
        if (RegGetDword(HKEY_CURRENT_USER, REG_APP, L"TaskVer", 0) < 3 || !RegGetStr(HKEY_CURRENT_USER, REG_APP, L"TaskPath", was, MAX_PATH) || _wcsicmp(me, was)) RunAction(ACT_AUTOSTART_ON);
    }
    DetectHardware();
    RelearnIfHardwareChanged();
    SessionRecover();
    PowerCrashRecover(); /* previous run died mid-game? put the user's power plan back, before any boost can start */

    DWORD sl = RegGetDword(HKEY_CURRENT_USER, REG_APP, L"Lang", 0xFFFFFFFF);
    if (sl <= 3) g_lang = (int)sl;
    else {
        WORD pl = PRIMARYLANGID(GetUserDefaultUILanguage());
        g_lang = pl == LANG_PERSIAN ? 0 : (pl == LANG_TURKISH ? 2 : (pl == LANG_AZERI ? 3 : 1));
    }
    { HDC sdc = GetDC(NULL); g_dpi = GetDeviceCaps(sdc, LOGPIXELSY) / 96.0f; ReleaseDC(NULL, sdc);
      RECT wa; SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
      float fit = (wa.bottom - wa.top - GetSystemMetrics(SM_CYCAPTION) - 16 * g_dpi) / (float)APPH;
      g_s = g_dpi < fit ? g_dpi : fit; }
    fBtn = MkFont(SC(14), FW_SEMIBOLD); fList = MkFont(SD(14), FW_NORMAL); fTag = MkFont(11, FW_SEMIBOLD);
    fNorm = MkFont(16, FW_NORMAL); fBold = MkFont(18, FW_BOLD); fBig = MkFont(34, FW_BOLD);
    fTitle = MkFont(28, FW_BOLD); fSmall = MkFont(14, FW_NORMAL); fToggle = MkFont(15, FW_NORMAL); fSign = MkFont(13, FW_SEMIBOLD);
    fOvBig = CreateFontW(-SD(28), 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, NONANTIALIASED_QUALITY, 0, L"Consolas");
    fOvSmall = CreateFontW(-SD(14), 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, NONANTIALIASED_QUALITY, 0, L"Consolas");

    WNDCLASSW wc; memset(&wc, 0, sizeof wc);
    wc.lpfnWndProc = WndProc; wc.hInstance = hi; wc.lpszClassName = L"ArasBoosterWnd";
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW); wc.hIcon = LoadIconW(hi, MAKEINTRESOURCEW(1));
    wc.hbrBackground = NULL;
    RegisterClassW(&wc);
    WNDCLASSW ow; memset(&ow, 0, sizeof ow);
    ow.lpfnWndProc = OvProc; ow.hInstance = hi; ow.lpszClassName = L"ArasOverlayWnd"; ow.hbrBackground = NULL;
    RegisterClassW(&ow);

    RECT r = { 0, 0, SC(APPW), SC(APPH) };
    AdjustWindowRect(&r, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);
    HWND h = CreateWindowW(L"ArasBoosterWnd", L"Aras Game Booster — Aras Developer",
                           WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN,
                           CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, NULL, NULL, hi, NULL);
    { BOOL dark = TRUE; DwmSetWindowAttribute(h, 20, &dark, sizeof dark); } /* dark title bar, ignored on old Windows */
    g_overlay = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                                L"ArasOverlayWnd", L"Aras FPS", WS_POPUP, 0, 0, SD(OVW), SD(OVH), NULL, NULL, hi, NULL);
    if (g_overlay) SetLayeredWindowAttributes(g_overlay, 0, 0, LWA_COLORKEY);
    CompanionStart(hi);
    Layout();
    ShowWindow(h, show); UpdateWindow(h);
    { HANDLE it = CreateThread(NULL, 0, InitThread, NULL, 0, NULL); if (it) CloseHandle(it); }
    { HANDLE dt = CreateThread(NULL, 0, DbThread, NULL, 0, NULL); if (dt) CloseHandle(dt); }
    { HANDLE wt = CreateThread(NULL, 0, WatchThread, NULL, 0, NULL); if (wt) CloseHandle(wt); }
    { HANDLE nt2 = CreateThread(NULL, 0, WebThread, NULL, 0, NULL); if (nt2) CloseHandle(nt2); }
    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    while (g_busy > 0) Sleep(100);   /* let a restore / decompress finish */
    if (mtx) CloseHandle(mtx);
    return 0;
}
