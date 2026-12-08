# Linux Snap Assist

X11 kullanan Linux masaüstleri için Windows benzeri pencere önerme uygulaması. Masaüstünün mevcut pencere yaslama özelliğini değiştirmez. Pencereyi sağa veya sola yasladığında boş yarıya yerleştirebileceğin diğer pencereleri gösterir.

**Lisans:** MIT

## Sürümler

- **ZZZ-Snap v0.6 (antiX / IceWM):** Düşük RAM kullanımı hedefleyen, C ve X11 ile yazılmış hafif pencere hizalama uygulaması. [İndirme ve kurulum](antix/README.md#türkçe).
- **Linux Snap Assist v0.3 (XFCE):** Python tabanlı X11 pencere önerme uygulaması. Aşağıdaki yönergeleri kullanabilirsin.

## XFCE sürümü v0.3

[English documentation](README.md)

## Özellikler

- Sağ ve sol yarıya yerleşen pencereleri algılar.
- Açık pencerelerin önizlemelerini, önizleme alınamazsa uygulama simgelerini gösterir.
- Bir pencere seçildiğinde boş yarıya yerleştirir.
- Boşluğa tıklayarak veya Esc ile kapanır.
- Sürekli ekran görüntüsü almaz; önizlemeler yalnızca panel açıldığında oluşturulur. Uygulama ağ bağlantısı veya telemetri kullanmaz.

## Uyumluluk

Linux Mint XFCE (X11) üzerinde kullanıcı tarafından test edildi. Cinnamon, MATE ve IceWM üzerinde henüz test edilmedi. Wayland desteklenmez. Arayüz şu anda Türkçedir. Ekranın yarısına elle boyutlandırılan bazı pencereler de paneli tetikleyebilir. Önizlemeler kompozitör desteğine bağlıdır. Bazı uygulamalar pencere boyutunu sınırlayabilir. Çoklu monitör kullanımı gerçek masaüstünde doğrulanmadı.

## Kurulum

```bash
sudo apt install python3-gi gir1.2-gtk-3.0 gir1.2-wnck-3.0 python3-xlib python3-pil
```

Depoyu indir veya klonla. Dosyanın bulunduğu klasörde terminal aç:

```bash
/usr/bin/python3 snap-assist.py
```

Birden fazla pencere aç ve birini ekranın sağına veya soluna yasla. Diğer pencereyi panelden seç. Uygulamayı durdurmak için terminalde Ctrl+C kullan.

Otomatik başlangıç ve kaldırma komutları için [README.md](README.md#start-automatically-on-login) dosyasına bak.

## Test

```bash
python3 snap-assist.py --self-test
python3 -m py_compile snap-assist.py
```

Bu kontroller geometri ve durum geçişlerini doğrular; grafik arayüz testlerinin yerine geçmez.

## Katkı

Hata bildirimlerine ve katkılara açıktır. Dağıtımını, masaüstü ortamını, oturum türünü ve hatayı yeniden oluşturma adımlarını belirt. Ekran görüntülerinde kişisel bilgileri paylaşma.

## Lisans

MIT — [LICENSE](LICENSE). Microsoft ve Linux Mint ile resmi bağlantısı olmayan bağımsız bir projedir.
