# Sonara

C++17 / Qt 6 / QML, Windows x64.

## Mimari
    src/auth/      Discord OAuth2 + PKCE, oturum saklama (hazır)
    src/presence/  Discord Rich Presence, yerel IPC (hazır)
    src/player/    yerel müzik çalar ve kütüphane (hazır); YouTube/Spotify planlandı
    src/update/    GitHub Releases, imza + SHA-256 (planlandı)
    bot/           kanal paylaşımı; ayrı sunucuda çalışır, token uygulamaya girmez (planlandı)
    qml/           Sonara tasarımına göre ana ekran (hazır)

## Aşamalar
1. İskelet, Discord girişi, build.yml, ikonlar
2. Tasarım görseline göre arayüz
3. Müzik çalar
4. Rich Presence ve ayarlar
5. Kanal paylaşım botu
6. Otomatik güncelleme

## Discord ayarı
Application ID `1585374803630629040` derlemeye gömülüdür (gizli değildir). Client secret ve bot token kullanılmaz, depoya koymayın.

Developer Portal:
1. OAuth2: "Public Client" açık.
2. Redirects: `http://127.0.0.1:53682/callback`
3. Rich Presence > Art Assets: logoyu `sonara` adıyla yükleyin.

### Rich Presence
OAuth'tan ayrıdır; açık Discord masaüstü uygulamasına yerel IPC ile bağlanır. Ayarlar'dan kapatılır. Yerel dosyaların kapakları
gösterilemez (Discord yalnızca yüklenmiş görsel veya herkese açık bağlantı kabul eder); `sonara` görseli kullanılır.
Profilde görünmezse Discord'da etkinlik paylaşımı ayarını kontrol edin.

### Bot
Sunucu kanalına paylaşım henüz yoktur. Token uygulamaya giremeyeceği için ayrı barındırılan bir servis gerekir.

## Derleme
    cmake -S . -B build
    cmake --build build --config Release
    ctest --test-dir build -C Release

## GitHub
Secret veya variable gerekmez. Actions > build > Run workflow; çıktı "Sonara-windows-x64" artifact'ıdır.
`v1.0.0` gibi bir etiket Release yayımlar. Otomatik güncelleme henüz yoktur.
