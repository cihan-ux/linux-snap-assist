# ZZZ-Snap v1.0

antiX Linux ve IceWM (X11) için geliştirilmiş hafif bir pencere hizalama ve Snap Assist uygulamasıdır. Eski bilgisayarlar ve düşük RAM kullanımı düşünülerek C ve Xlib ile yazılmıştır.

[English README](README.md)

**İndir:** [ZZZ-Snap-v1.0.zip](antix/ZZZ-Snap-v1.0.zip) (x86-64, yaklaşık 31 KiB).

## Özellikler

- Pencereleri ekranın sağ ve sol yarısına ya da köşelerine sürükleyerek yerleştirme.
- Üst kenara sürükleyerek pencereyi büyütme.
- Büyütülmüş pencereyi aşağı çekerek önceki boyutuna döndürme ve fareyle taşımaya devam etme.
- Yaslama öncesi normal pencere boyutlarını hatırlama.
- Ekranın boş kısmına yerleştirilecek diğer pencereyi büyük uygulama simgeleriyle seçme.
- Klavye ile gezinme, Esc veya boşluğa tıklayarak seçim panelini kapatma.
- Düşük kaynak kullanımı ve oturum açıldığında otomatik başlatma.

## Kurulum (antiX / IceWM)

IceWM masaüstü oturumunda ZIP dosyasını indir ve ayıkla. Ayıklanan klasörün bulunduğu dizinde terminal aç:

```bash
sh zzz-snap-v10/install.sh
```

Alternatif olarak depoyu klonlayabilirsin:

```bash
git clone https://github.com/cihan-ux/linux-snap-assist.git
cd linux-snap-assist/antix
sh install.sh
```

Kurulum için sudo gerekmez. Hazır çalıştırılabilir dosya x86-64 mimarisi içindir; libX11 ve IceWM'in `icesh` aracını gerektirir.

## Kaynaktan derleme

Depo ana dizininden:

```bash
cd antix
sudo apt install build-essential libx11-dev
gcc -O2 zzz-snap.c -o zzz-snap -lX11
sh install.sh
```

## RAM kullanımı

**Ölçülen RAM kullanımı: yaklaşık 3,1 MiB (3.208 KiB RSS).** Ölçüm, 4 GB RAM'li Grundig dizüstü bilgisayarda antiX 26.1 ve IceWM 4.1.0 üzerinde yapıldı. Bu tek bir süreç belleği ölçümüdür; ortalama veya garanti edilen maksimum değer değildir.

ZZZ-Snap yerel bir C uygulamasıdır. Python veya GTK gerektirmez; pencere simgelerini yalnızca seçim paneli açıldığında yükler. Gerçek RAM tüketimi sisteme ve açık pencerelere göre değişir.

Çalışırken RAM kullanımını KiB cinsinden görmek için:

```bash
ps -C zzz-snap -o pid,rss,%mem,comm
```

## Uyumluluk

- antiX 26.1, IceWM 4.1.0 ve X11 üzerinde kullanıcı tarafından test edildi.
- Yedi otomatik geometri testi geçti.
- Diğer dağıtımların IceWM oturumlarında çalışma durumu doğrulanmadı.
- Wayland ve diğer pencere yöneticileri bu sürümün destek kapsamı dışındadır.
- Arayüz Türkçedir.

[Ayrıntılı sürüm ve kurulum bilgileri](antix/README.md#türkçe).

## Önceki sürüm

Eski Python/XFCE prototipi [snap-assist.py](snap-assist.py) dosyasında korunmaktadır. ZZZ-Snap v1.0'dan ayrı bir uygulamadır. [Eski kurulum bilgileri](https://github.com/cihan-ux/linux-snap-assist/blob/2bbb3ed54e26584fd83252eaa432f0571a7cb744/README.tr.md) depo geçmişindedir.

## Katkı ve lisans

Hata bildirimlerine ve katkılara açıktır. Bildirimlerde dağıtımını, IceWM sürümünü ve hatayı yeniden oluşturma adımlarını belirt.

MIT — [LICENSE](LICENSE).
