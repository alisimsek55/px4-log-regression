# PX4 uçuş logu regresyon testi

[![CI](https://github.com/alisimsek55/px4-log-regression/actions/workflows/ci.yml/badge.svg)](https://github.com/alisimsek55/px4-log-regression/actions/workflows/ci.yml) · [English](README.md)

Uçuş logunu okuyan ve sabit kanatlı uçak Offboard hedefine yönlendirilmediğinde hata kodu veren, böylece CI'ı durdurabilen bir C++ aracı.

![Solda: v1.18.0'da komut edilen yön hedefi giderek büyüyen bir açıyla ıskalıyor, düzeltmeyle hedefe bakıyor. Sağda: yön hatası v1.18.0'da 15 dereceden 58 dereceye çıkıyor, düzeltmeyle 0,3 derecenin altında kalıyor.](docs/course_error.png)

Gerçek bir hatadan yola çıkıyor. PX4 v1.18.0'da Mission modundan Offboard'a geçen sabit kanatlı uçak, hedefine gitmek yerine enlem 0, boylam 0'dan çizilen bir hattı izliyordu. Hatayı uçağımızı simülasyonda test ederken buldum ve nedenini üç uçuş loguyla [PX4 #30130](https://github.com/PX4/PX4-Autopilot/issues/30130) kaydında bildirdim. PX4'e başka bir katkıcının düzeltmesi [#30271](https://github.com/PX4/PX4-Autopilot/pull/30271) ile girdi. Bu repo o logları teste dönüştürüyor.

## Sonuç

Araç, komut edilen yönü uçaktan hedefe bakan yönle karşılaştırıyor ve en büyük farkı veriyor.

| Simülasyon uçuşu | Yön hatası | Hattan sapma | Karar |
| --- | --- | --- | --- |
| v1.18.0 ([log](https://logs.px4.io/plot_app?log=ed2e10ac-69ea-48bf-ac20-48fe6bd7779e)) | 15,4° - 58,5° | en çok 336 m | FAIL |
| v1.18.0, iki satırlık düzeltmemle ([log](https://logs.px4.io/plot_app?log=9319a6f2-421f-48d7-9b45-73aa52ddc0b6)) | en çok 0,23° | 0,01 mm'den az | PASS |
| Hatanın olmadığı eski sürüm, cf50ecf41b ([log](https://logs.px4.io/plot_app?log=fba3f30e-36b9-4dcd-972f-ce5fb0754ef7)) | en çok 0,26° | 0,01 mm'den az | PASS |

PX4 SITL ve Gazebo; Offboard'a geçtikten sonraki 1-20. saniyeler, uçuş başına 190 örnek. İki satırlık düzeltme, hata kaydında önerdiğim sürüm. PX4'e giren değişiklik aynı bayrakları Offboard başlarken de sıfırlıyor; bu loglar o kısmı kapsamıyor.

**Neden hattan sapmaya bakılmıyor?** Bu üç logu ayırıyor ama sağlam bir uçuşu doğrulayamıyor. Uçak bir hattı değil bir noktayı hedeflediğinde sapılacak bir hat olmadığı için değer sıfıra yakın kalıyor.

**Neden 5 derece?** Sağlam uçuşlardaki en büyük hata 0,26°, hatalı uçuştaki en küçük hata 15,4°. 5° iki tarafta da geniş pay bırakıyor. Yalnız üç uçuş olduğu için bu istatistiksel değil, gerekçeli bir seçim; 5°'nin altındaki bir hata geçer.

## Çalıştırma

Linux, CMake 3.20+ ve C++17 derleyicisi:

```bash
cmake -B build && cmake --build build
ctest --test-dir build --output-on-failure
./build/course_check data/v1.18.0_unpatched.csv 5
```

Çıkış kodu: 0 geçti, 1 yön hatası sınırın üstünde, 2 kullanım ya da girdi hatası.

## Testin kendisi nasıl sınanıyor

- **Hatayı yakalamak zorunda.** CI, v1.18.0 logunda 1 kodunu ve `FAIL` çıktısını bekliyor. Okunamayan dosya ya da çökme "yakaladı" sayılmıyor.
- **Bozuk veri geçemez.** Uçak Offboard'dan çıkarsa, hedef bilgisi eskirse ya da konum eksik, geçersiz veya sıfırlanmışsa çıkarma betiği duruyor. C++ tarafı 18 saniyeden kısa logları, zaman boşluklarını, NaN değerleri ve bozuk satırları reddediyor. Her durumun testi var.
- **Loglar sabitlendi.** Kısalmış ya da yön hatası değişmiş bir CSV birim testlerinden geçemiyor.
- **İkinci hesap:** [`tools/cross_check.py`](tools/cross_check.py) aynı sonucu NumPy'da farklı bir formülle hesaplıyor, CI ikisini karşılaştırıyor.
- CI C++ testlerini bellek ve tanımsız davranış denetimleriyle (sanitizer) bir kez daha çalıştırıyor.

## Kendi logunu denetle

```bash
pip install pyulog numpy
python tools/extract.py flight.ulg flight.csv
./build/course_check flight.csv 5
```

Logda konum hedefiyle en az 20 saniyelik Offboard uçuşu olmalı ve başlangıçta hedef uzakta bulunmalı.

## Sınırları

- Veri gerçek uçuştan değil, simülasyondan.
- CI bu aracı kayıtlı üç logla sınıyor. PX4'ü derlemiyor ve uçurmuyor; PX4'teki yeni bir hatayı kendiliğinden fark etmez.
- Tek senaryodaki tek hata türünü kapsıyor; uçağın komut edilen yönü ne kadar iyi izlediğini ölçmüyor.
- Hedefe yaklaşınca sabit kanatlı uçak dönmek zorunda, yönü artık hedefe bakmıyor. Bu loglarda hedef hep yaklaşık 350 m ileride.

Yapay zekâ destekli geliştirmeyle (Claude Code) hazırlandı. [MIT](LICENSE)
