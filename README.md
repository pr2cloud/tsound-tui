# TSound

**TSound**, düşük kaynak tüketimi ses sistemi isteyenler için **C++17**, **ncursesw** ve **libmpv** kullanılarak geliştirilmiş, sıfır şişkinlik (zero-bloat) odaklı hafif bir terminal (TUI) müzik çalar ve etiket düzenleme aracıdır.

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
└── README.md
```

---

## Gereksinimler

### AlmaLinux / RHEL / Fedora
```bash
sudo dnf install gcc-c++ make ncurses-devel mpv-libs-devel ffmpeg-free
```

### Debian / Ubuntu
```bash
sudo apt install g++ make libncursesw5-dev libmpv-dev ffmpeg
```

---

## Derleme ve Kurulum

```bash
# Projeyi ve tsound-tag aracını derle
make

# (İsteğe bağlı) Sistem geneline /usr/local/bin/tsound olarak kur
sudo make install
```

Derleme çıktılarını temizlemek için:
```bash
make clean
```

---

## Kullanım

### 1. Müzik Çalar (`player` / `tsound`)

İlk çalıştırmada müzik klasörünüzü parametre olarak vererek `playlist.tsv` önbelleğini oluşturun:
```bash
./player ~/Music
```

Sonraki çalıştırmalarda klasör yolu vermeden anında başlatabilirsiniz:
```bash
./player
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
./tsound-tag ~/Music/parca.mp3
```

`Title`, `Artist` veya `Album` etiketlerini güncellemek için (yalnızca değiştirmek istediğiniz parametreleri vermeniz yeterlidir):
```bash
./tsound-tag ~/Music/parca.mp3 --title "Yeni Parça Adı" --artist "Sanatçı Adı" --album "Albüm Adı"
```

Kısa parametreler: `-t` (`--title`), `-a` (`--artist`), `-l` (`--album`).

> **Not:** Etiketleri güncelledikten sonra `playlist.tsv` önbelleğini yenilemek için oynatıcıyı klasör yoluyla bir kez çalıştırın (`./player ~/Music`).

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

MIT License
