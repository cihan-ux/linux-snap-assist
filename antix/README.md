# ZZZ-Snap v1.0

A lightweight window snapping and Snap Assist utility for antiX Linux and IceWM on X11. Designed for older computers and low RAM usage.

[Turkish instructions / Türkçe](#türkçe)

**Download:** [ZZZ-Snap-v1.0.zip](ZZZ-Snap-v1.0.zip) (x86-64, 31 KiB ZIP). Extract the archive and run `sh zzz-snap-v10/install.sh` from the directory containing the extracted folder.

## What's new in 1.0

- Drag a maximized window down to restore it and continue moving it while holding the mouse button.
- Remembers regular window dimensions before snapping and uses them instead of full-height tiled dimensions when restoring.
- If no saved size is available, reduces nearly full-screen dimensions to give the window room to move.
- Maintains the existing Snap Assist, corner snapping and top-edge maximize behavior.
- Manually tested and accepted by the project user on antiX with IceWM; seven automated geometry cases passed. Other distributions, unusual window decorations, minimum-size constraints and multi-monitor configurations may behave differently.

## Features

- Drag a window to a screen edge to snap it into a half or a corner into a quarter; drag to the top edge to maximize.
- Choose another open window from the opposite-slot suggestion panel.
- Large 64-pixel application icons, keyboard navigation, and dismissal with Esc or a click on empty space.
- The suggestion panel stays closed when the destination is already filled.
- Native C and Xlib implementation with IceWM's `icesh` tool. Icons are loaded on demand when the chooser appears. No Python interpreter or GTK toolkit is required by this edition.
- Runs locally and supports automatic startup.

## Install (antiX / IceWM, x86-64)

Sign in to the IceWM desktop before running the installer. Download the repository ZIP from the GitHub Code menu, extract it, and open a terminal in the extracted repository directory.

```bash
cd antix
sh install.sh
```

Or clone the repository:

```bash
git clone https://github.com/cihan-ux/linux-snap-assist.git
cd linux-snap-assist/antix
sh install.sh
```

The included x86-64 executable requires compatible Linux libraries (including libX11) and `icesh`. The installer runs as your regular user, installs into `~/.local/bin` and sets up session startup. If you have a different CPU architecture or need to rebuild for your distribution, use the source build below.

## Build from source

```bash
sudo apt install build-essential libx11-dev
gcc -O2 zzz-snap.c -o zzz-snap -lX11
sh install.sh
```

Use the build command from this directory in an IceWM session.

## RAM usage

**Measured RAM usage: approximately 3.1 MiB (3,208 KiB RSS)** on antiX 26.1 with IceWM 4.1.0, on a Grundig laptop with 4 GB RAM. This is a single process-memory measurement, not a guaranteed maximum or an average.

The application is designed for a low memory footprint and older hardware. It uses a native executable and fills the chooser's icons on demand. Actual RAM usage depends on your system and open windows. To see resident memory in KiB while running:

```bash
ps -C zzz-snap -o pid,rss,%mem,comm
```

## Compatibility and license

Intended for antiX with IceWM on X11. Other window managers and Wayland are outside the current implementation's supported scope. The interface is currently in Turkish. Distributed under the repository's [MIT license](../LICENSE).

## Türkçe

**İndir:** [ZZZ-Snap-v1.0.zip](ZZZ-Snap-v1.0.zip) (x86-64). Arşivi ayıkladıktan sonra ayıklanan klasörün bulunduğu dizinden `sh zzz-snap-v10/install.sh` komutunu çalıştır.

### 1.0 yenilikleri

- Büyütülmüş pencereyi aşağı çekince eski boyutuna dönerek fareyi takip etme.
- Yaslama öncesi normal pencere boyutlarını hatırlama.
- Önceki boyut bilinmediğinde ekranı neredeyse tamamen kaplayan boyutları azaltma.
- Mevcut Snap Assist, köşe yaslama ve üstten büyütme özelliklerini koruma.
- antiX / IceWM üzerinde proje kullanıcısı tarafından denenip onaylandı; 7 otomatik geometri testi geçti. Diğer dağıtımlar, çoklu monitör ve özel pencere boyutu sınırları ayrıca test edilmelidir.


ZZZ-Snap v1.0, antiX Linux ve IceWM için geliştirilen düşük RAM kullanımını hedefleyen hafif bir pencere hizalama uygulamasıdır. C ve Xlib ile yazılmıştır; pencere simgelerini seçim paneli açıldığında gerektiği kadar yükler.

### Özellikler

- Pencereyi ekran kenarına sürükleyerek ikiye veya köşeye sürükleyerek dörde bölme.
- Üst kenara sürükleyerek büyütme.
- Boş alana yerleştirilecek diğer pencereyi büyük simgeli panelden seçme.
- Esc veya boşluğa tıklayarak paneli kapatma.
- Düşük kaynak kullanımı ve oturum açılışında otomatik başlatma.

### Kurulum

antiX'te IceWM masaüstünü aç. GitHub üzerinden depoyu ZIP olarak indir ve ayıkla. Ayıklanan depo klasöründe terminal açarak şu komutları çalıştır:

```bash
cd antix
sh install.sh
```

Hazır çalıştırılabilir dosya x86-64 içindir. Kurulum için sudo gerekmez. Kaynaktan derlemek için yukarıdaki **Build from source** bölümünü kullanabilirsin.

**Ölçülen RAM kullanımı: yaklaşık 3,1 MiB (3.208 KiB RSS).** Ölçüm, 4 GB RAM'li Grundig dizüstü bilgisayarda antiX 26.1 ve IceWM 4.1.0 üzerinde yapıldı. Bu tek bir süreç belleği ölçümüdür; ortalama veya garanti edilen maksimum değer değildir.

RAM kullanımını KiB cinsinden görmek için:

```bash
ps -C zzz-snap -o pid,rss,%mem,comm
```

RAM tüketimi donanıma ve açık pencerelere göre değişebilir. Lisans [MIT](../LICENSE).
