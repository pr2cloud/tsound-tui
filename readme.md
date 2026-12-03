#### Proje Özeti: Hafif C++ Terminal (TUI) Müzik Çalar

#### 1. Hedef Ortam & Donanım

* **İşletim Sistemi:** AlmaLinux 9
* **Pencere Yöneticisi:** i3 (X11)
* **Donanım:** Celeron işlemci, 4 GB RAM
* **Temel Hedef:** Minimum RAM/CPU tüketimi, sıfır gecikme, harici veritabanı veya ağır arayüz bağımlılığı olmadan tek binary ile çalışma.

#### 2. Geliştirici Profili

* QBasic, Pascal, C++ ve veritabanı sistemlerine hakim.
* Düşük seviyeli bellek yönetimi, işaretçiler (pointers), dosya G/Ç ve doğrudan C API çağrıları kullanılabilir.

#### 3. Mimari & Teknoloji Yığını

* **Programlama Dili:** Modern C++ (g++ player.cpp -o player -lncurses -lmpv -O2)
* **Arayüz Katmanı (TUI):** ncurses (ncurses-devel sistemde kurulu; koordinatlı çizim, çift tamponlama ve anlık klavye yakalama).
* **Ses & Decoder Motoru:** Gömülü libmpv C API (mpv/client.h — FFmpeg tabanlı tüm format çözücüleri ve PipeWire/ALSA ses çıkışını tek kütüphanede barındırır; mpv-libs-devel ile linklenecek).
* **Veri & Çalma Listesi Formatı:** Tek bir **Tab-Delimited (.tsv)** düz metin dosyası: 

  * Yapı: Başlık \t Sanatçı \t Süre \t Dosya_Yolu
  * Okuma Stratejisi: Açılışta tek seferde belleğe okuma ve std::string_view ile sıfır kopyalamalı (zero-copy) ayrıştırma.

#### 4. Sonraki Adım (Yeni Oturum Başlangıcı)

1. mpv-libs-devel paketinin kurulum kontrolü.
2. Müzik klasörünü tarayıp playlist.tsv dosyasını oluşturan ve ncurses + libmpv ile çalan ilk derlenebilir player.cpp prototipinin yazılması.
