# TSound

**TSound**, düşük kaynak tüketimli Linux sistemler (ör. i3wm, AlmaLinux/RHEL, eski donanımlar) için **C++17**, **ncursesw** ve **libmpv** kullanılarak geliştirilmiş, sıfır şişkinlik (zero-bloat) odaklı hafif bir terminal (TUI) müzik çalar ve etiket düzenleme aracıdır.

## Özellikler

- **Ultra Düşük Kaynak Tüketimi:** Tek seferlik tampon okuma ve `std::string_view` tabanlı *zero-copy* TSV ayrıştırma ile binlerce parçalık listeleri milisaniyeler içinde yükler.
- **Tam UTF-8 & Türkçe Desteği:** Terminal sütun genişliğine (`wcwidth`) duyarlı metin kırpma ve `towlower` tabanlı büyük/küçük harf duyarsız anlık arama (`ş, ğ, ü, ö, ç, ı, İ`).
- **Temiz ve Senkronize TUI:** Üst satırda arka plan rengiyle akan ilerleme çubuğu, sabit sütun başlıkları, aktif satır boşluklandırması ve alt durum/kısayol barları.
- **Metadata & Süre Okuma:** İlk taramada `ffprobe` üzerinden başlık, sanatçı ve parça süresi bilgilerini otomatik çıkarıp `playlist.tsv` önbelleğine kaydeder.
- **Harici Hook (Kanca) Desteği:** Parça değişimi ve duraklatma olaylarında `~/.config/tsound/on_track_change.sh` betiğini tetikler (`notify-send`, `i3bar`, `polybar` entegrasyonu için).
- **CLI Etiket Aracı (`tsound-tag`):** Ses dosyalarının `Title`, `Artist` ve `Album` etiketlerini terminalden okuma ve değiştirme aracı.

---

## Proje Mimarisi

```text
tsound/
├── src/
│   ├── main.cpp            # Ana olay döngüsü ve uygulama kontrol akışı
│   ├── engine.hpp/.cpp     # libmpv ses motoru soyutlaması
│   ├── filereader.hpp/.cpp # Klasör tarayıcı ve zero-copy TSV okuyucu
│   ├── ui.hpp/.cpp         # ncursesw arayüz çizimi ve klavye girdi yöneticisi
│   └── utils.hpp/.cpp      # UTF-8 kırpma, zaman formatlama, arama ve hook yardımcıları
├── tools/
│   └── tsound_tag.cpp      # Bağımsız CLI metadata okuma/yazma aracı
├── Makefile                # Otomatik derleme ve kurulum kuralları
├── LICENSE                 # MIT Lisansı
└── README.md
```

---

## Sistem Bağımlılıkları

Projeyi kaynak koddan derlemek için **Development** paketleri, yalnızca derlenmiş ikili dosyaları çalıştırmak için ise **Production (Runtime)** paketleri yeterlidir.

### 1. Development (Derleme) Bağımlılıkları

| Bileşen | Açıklama | AlmaLinux / RHEL / Fedora | Debian / Ubuntu |
| :--- | :--- | :--- | :--- |
| **C++17 Derleyici** | `g++` (GCC 8+ veya Clang 7+) | `gcc-c++` | `g++` |
| **Build Aracı** | GNU Make | `make` | `make` |
| **ncursesw Başlıkları** | Geniş karakter (UTF-8) TUI geliştirme dosyaları | `ncurses-devel` | `libncursesw5-dev` |
| **libmpv Başlıkları** | `mpv/client.h` C API geliştirme dosyaları | `mpv-libs-devel` | `libmpv-dev` |

**Tek komutla Development kurulumu:**
```bash
# AlmaLinux / RHEL / Fedora (EPEL & RPM Fusion etkin olmalıdır)
sudo dnf install gcc-c++ make ncurses-devel mpv-libs-devel ffmpeg-free

# Debian / Ubuntu
sudo apt update && sudo apt install g++ make libncursesw5-dev libmpv-dev ffmpeg
```

---

### 2. Production (Çalışma Zamanı) Bağımlılıkları

Derlenmiş `tsound` (`player`) ve `tsound-tag` ikili dosyalarını başka bir makineye taşıdığınızda derleyiciye veya `-devel` paketlerine ihtiyaç yoktur; yalnızca aşağıdaki çalışma zamanı paketlerinin bulunması yeterlidir:

| Bileşen | Açıklama | AlmaLinux / RHEL / Fedora | Debian / Ubuntu |
| :--- | :--- | :--- | :--- |
| **ncursesw Runtime** | Terminal arayüzü çalışma zamanı kütüphanesi | `ncurses-libs` | `libncursesw6` |
| **libmpv Runtime** | Ses çözümleme ve çıkış motoru | `mpv-libs` | `libmpv2` (veya `libmpv1`) |
| **FFmpeg / FFprobe** | İlk klasör taramasında metadata okuma ve `tsound-tag` için | `ffmpeg-free` | `ffmpeg` |

**Tek komutla Production kurulumu:**
```bash
# AlmaLinux / RHEL / Fedora
sudo dnf install ncurses-libs mpv-libs ffmpeg-free

# Debian / Ubuntu
sudo apt update && sudo apt install libncursesw6 libmpv2 ffmpeg
```

---

## Derleme (Build) ve Kurulum Adımları

### 1. Kaynak Koddan Derleme (Development)

Depoyu klonlayın ve `make` ile hem ana oynatıcıyı (`player`) hem de etiket aracını (`tsound-tag`) derleyin:

```bash
git clone <repo-adresi> tsound
cd tsound
make
```

Bu adım sonunda proje kök dizininde iki çalıştırılabilir ikili oluşur:
- `./player` — Terminal müzik çalar
- `./tsound-tag` — CLI metadata okuma/yazma aracı

Derleme ara dosyalarını (`build/`) ve ikilileri temizlemek için:
```bash
make clean
```

### 2. Sisteme Kurulum (Production)

Uygulamayı `/usr/local/bin` altına kurarak sistemin herhangi bir dizininden doğrudan `tsound` ve `tsound-tag` komutlarıyla çalıştırmak için:

```bash
sudo make install
```

Sistemden kaldırmak için:
```bash
sudo make uninstall
```

---

## Kullanım

### 1. Müzik Çalar (`tsound` / `./player`)

İlk çalıştırmada müzik klasörünüzü parametre olarak vererek `playlist.tsv` önbelleğini oluşturun:
```bash
tsound ~/Music
```

Sonraki çalıştırmalarda klasör yolu vermeden doğrudan başlatabilirsiniz:
```bash
tsound
```

### 2. Klavye Kısayolları

| Tuş | İşlev |
| :--- | :--- |
| `↑` / `↓` veya `k` / `j` | Listede yukarı / aşağı gezinme |
| `PageUp` / `PageDown` | Sayfa bazlı hızlı kaydırma |
| `Enter` | Seçili parçayı çal |
| `Space` | Duraklat / Devam ettir |
| `←` / `→` | 5 saniye geri / ileri sar |
| `+` / `-` | Ses seviyesini artır / azalt (`%0` – `%130`) |
| `n` / `p` | Sonraki / Önceki parça |
| `s` | Karışık çalma (*Shuffle*) aç / kapat |
| `Ctrl+F` | Canlı arama modunu aç |
| `ESC` | Arama modundan çık veya aktif filtreyi temizle |
| `q` | Uygulamadan çık |

---

### 3. Etiket Düzenleyici (`tsound-tag`)

Ses dosyalarının metadata bilgilerini okumak için:
```bash
tsound-tag ~/Music/parca.mp3
```

`Title`, `Artist` veya `Album` etiketlerini güncellemek için (yalnızca değiştirmek istediğiniz parametreleri vermeniz yeterlidir):
```bash
tsound-tag ~/Music/parca.mp3 --title "Yeni Parça Adı" --artist "Sanatçı Adı" --album "Albüm Adı"
```

Kısa parametreler: `-t` (`--title`), `-a` (`--artist`), `-l` (`--album`).

> **Not:** Etiketleri güncelledikten sonra `playlist.tsv` önbelleğini yenilemek için oynatıcıyı klasör yoluyla bir kez çalıştırın (`tsound ~/Music`).

---

## Harici Eklenti / Bildirim Kancası (Hook)

Parça her değiştiğinde veya duraklatıldığında otomatik bildirim almak için `~/.config/tsound/on_track_change.sh` dosyasını oluşturup çalıştırma izni verebilirsiniz:

```bash
mkdir -p ~/.config/tsound
cat << 'HOOK' > ~/.config/tsound/on_track_change.sh
#!/usr/bin/env bash
STATE="\$1"   # playing veya paused
ARTIST="\$2"
TITLE="\$3"

if [ "\$STATE" = "playing" ]; then
    notify-send -u low "TSound" "ARTIST - TITLE"
fi
HOOK
chmod +x ~/.config/tsound/on_track_change.sh
```

---

## Lisans

Bu proje [MIT Lisansı](LICENSE) altında lisanslanmıştır.
