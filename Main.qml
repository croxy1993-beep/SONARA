import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Dialogs

// 1672x941 canvas matching the Sonara design, scaled to the window.
ApplicationWindow {
    id: win
    visible: true; width: 1280; height: 721; minimumWidth: 1100; minimumHeight: 620
    title: "Sonara"; color: "#0a0318"
    property color accent: player.accent
    property string page: "home"
    function soon() { toast.text = "Bu özellik henüz hazır değil."; hide.restart() }
    function show(v) { player.view = v; page = "list" }
    property string infoTitle: ""
    function info(n) { infoTitle = n; page = "info" }
    function time(ms) { var s = Math.floor(ms / 1000); return Math.floor(s / 60) + ":" + ("0" + s % 60).slice(-2) }

    component Panel: Rectangle { radius: 16; color: "#150730"; border.color: Qt.darker(win.accent, 1.5) }
    component T: Text { color: "white"; font.pixelSize: 15; elide: Text.ElideRight }
    component Btn: Rectangle {
        property alias text: l.text
        property bool on: false
        signal clicked()
        width: 44; height: 44; radius: height / 2
        color: on || m.containsMouse ? win.accent : "#220c48"
        border.color: win.accent
        Behavior on color { ColorAnimation { duration: 150 } }
        T { id: l; anchors.centerIn: parent }
        MouseArea { id: m; anchors.fill: parent; hoverEnabled: true; onClicked: parent.clicked() }
    }
    FolderDialog { id: folder; onAccepted: { player.addFolder(selectedFolder); win.show("all") } }
    FileDialog { id: files; fileMode: FileDialog.OpenFiles
        nameFilters: ["Müzik (*.mp3 *.flac *.wav *.ogg *.m4a *.aac *.opus *.wma)"]
        onAccepted: { player.addFiles(selectedFiles); win.show("all") } }
    Shortcut { sequence: "Ctrl+K"; onActivated: search.forceActiveFocus() }

    Item {
        width: 1672; height: 941; anchors.centerIn: parent
        scale: Math.min(win.width / width, win.height / height)

        Panel { x: 12; y: 10; width: 295; height: 735
            Image { x: 14; y: 14; width: 54; height: 54; source: "../assets/sonara.png" }
            T { x: 82; y: 16; text: "Sonara"; font.pixelSize: 28; font.bold: true }
            T { x: 82; y: 52; text: "Müziğin En Güzel Hali ♫"; font.pixelSize: 13 }
            Image { x: 22; y: 98; width: 70; height: 70; source: auth.avatarUrl }
            T { x: 110; y: 114; width: 170; text: auth.username; font.pixelSize: 18; font.bold: true }
            T { x: 110; y: 140; text: "● Çevrimiçi"; color: "#2be38a"; font.pixelSize: 13 }
            Column { x: 16; y: 192
                Repeater {
                    model: ["Ana Sayfa", "Keşfet", "Müzik Kütüphanesi", "Arkadaşlar", "Sohbet", "Birlikte Dinle", "AI DJ",
                            "Oyun Modu", "Tema Stüdyosu", "Favoriler", "İndirilenler", "Ayarlar"]
                    delegate: Rectangle {
                        required property string modelData
                        width: 263; height: 38; radius: 10
                        color: (modelData === "Ana Sayfa" && win.page === "home") ? win.accent : hover.containsMouse ? "#2a1058" : "transparent"
                        T { x: 58; anchors.verticalCenter: parent.verticalCenter; text: parent.modelData }
                        MouseArea { id: hover; anchors.fill: parent; hoverEnabled: true
                            onClicked: {
                                var n = parent.modelData
                                if (n === "Ana Sayfa") win.page = "home"
                                else if (n === "Müzik Kütüphanesi") win.show("all")
                                else if (n === "Favoriler") win.show("fav")
                                else if (n === "Ayarlar") settings.open()
                                else if (n === "Keşfet") win.show("all")
                                else win.info(n)
                            } }
                    }
                }
            }
        }
        TextField { id: search; x: 332; y: 18; width: 842; height: 48; leftPadding: 70; color: "white"
            placeholderText: "Kütüphanende şarkı ara...   (Ctrl + K)"; placeholderTextColor: "#b9a6dc"
            background: Panel { radius: 24 }
            onTextEdited: { player.query = text; win.page = "list" } }

        // Home
        Item { visible: win.page === "home"
            Panel { x: 330; y: 80; width: 969; height: 289
                Image { x: 311; y: 2; width: 656; height: 285; source: "../assets/hero.png" }
                T { x: 37; y: 55; text: "Sonara"; font.pixelSize: 60; font.bold: true }
                T { x: 37; y: 122; text: "Müziğin En Güzel Hali"; font.pixelSize: 28; font.bold: true }
                T { x: 37; y: 165; text: "Müziği keşfet, arkadaşlarınla paylaş,\nher anın tadını çıkar!"; font.pixelSize: 17 }
                Btn { x: 37; y: 226; width: 128; height: 40; text: "Keşfet →"; on: true; onClicked: win.show("all") }
                Btn { x: 196; y: 218; width: 55; height: 55; text: "▶"; onClicked: player.toggle() }
            }
            Repeater {
                model: [["YouTube Şarkıları", "Yakında", "#ff2b3d"], ["Spotify", "Yakında", "#1ed760"],
                        ["Popüler Listeler", "Yakında", "#ff7a2b"], ["AI DJ", "Yakında", "#c56bff"]]
                delegate: Panel {
                    required property var modelData
                    required property int index
                    x: 330 + index * 248; y: 384; width: 230; height: 103
                    Rectangle { x: 22; y: 25; width: 52; height: 40; radius: 12; color: parent.modelData[2] }
                    T { x: 92; y: 28; width: 132; text: parent.modelData[0]; font.bold: true }
                    T { x: 92; y: 58; text: parent.modelData[1]; color: "#b9a6dc" }
                    MouseArea { anchors.fill: parent; onClicked: win.soon() }
                }
            }
            T { x: 334; y: 512; text: "★ Sana Özel Öneriler"; font.pixelSize: 18; font.bold: true }
            Repeater {
                model: ["Gece Modu", "Türkçe Hitler", "Yabancı Pop", "Oyun Müzikleri", "Lo-fi Vibes"]
                delegate: Panel {
                    required property string modelData
                    required property int index
                    x: 334 + index * 196; y: 551; width: 179; height: 178
                    Image { x: 2; y: 2; width: 175; height: 119; source: "../assets/card" + parent.index + ".png" }
                    T { x: 10; y: 130; text: parent.modelData; font.bold: true }
                    T { x: 10; y: 154; text: "Liste henüz boş"; color: "#b9a6dc"; font.pixelSize: 13 }
                    MouseArea { anchors.fill: parent; onClicked: win.soon() }
                }
            }
        }
        // Library, favorites, recents, playlists
        Panel { visible: win.page === "list"; x: 330; y: 80; width: 969; height: 649
            Row { x: 16; y: 16; spacing: 8
                Repeater { model: [["Tümü", "all"], ["Favoriler", "fav"], ["Son dinlenenler", "recent"]].concat(player.playlists.map(n => [n, "list:" + n]))
                    delegate: Btn { required property var modelData; width: 140; height: 36; text: modelData[0]
                        on: player.view === modelData[1]; onClicked: player.view = modelData[1] } }
            }
            Row { x: 16; y: 64; spacing: 8
                Btn { width: 130; height: 36; text: "Klasör ekle"; onClicked: folder.open() }
                Btn { width: 130; height: 36; text: "Dosya ekle"; onClicked: files.open() }
                TextField { id: listName; width: 220; height: 36; placeholderText: "Çalma listesi adı" }
                Btn { width: 190; height: 36; text: "Çalanı listeye ekle"; onClicked: player.addToPlaylist(listName.text) }
            }
            ListView { x: 16; y: 112; width: 937; height: 520; clip: true; spacing: 4; model: player.tracks
                delegate: Rectangle {
                    id: item
                    required property var modelData
                    width: ListView.view.width; height: 56; radius: 8
                    color: modelData.path === player.current ? Qt.darker(win.accent, 1.6) : row.containsMouse ? "#2a1058" : "transparent"
                    MouseArea { id: row; anchors.fill: parent; hoverEnabled: true; onClicked: player.play(item.modelData.path) }
                    Image { x: 6; y: 6; width: 44; height: 44; source: item.modelData.cover || "../assets/sonara.png" }
                    T { x: 62; y: 8; width: 640; text: item.modelData.title }
                    T { x: 62; y: 31; width: 640; text: item.modelData.info; color: "#b9a6dc"; font.pixelSize: 12 }
                    Btn { x: 720; y: 10; width: 36; height: 36; text: item.modelData.fav ? "♥" : "♡"; onClicked: player.toggleFavoritePath(item.modelData.path) }
                    Btn { x: 764; y: 10; width: 80; height: 36; text: "+ Liste"; onClicked: player.addToPlaylist(listName.text || "Listem", item.modelData.path) }
                    Btn { x: 852; y: 10; width: 72; height: 36; text: "Kaldır"; onClicked: player.remove(item.modelData.path) }
                }
                T { anchors.centerIn: parent; visible: parent.count === 0; text: "Müzik dosyalarını buraya sürükleyin veya \"Klasör ekle\"ye basın." }
            }
        }
        Panel { visible: win.page === "info"; x: 330; y: 80; width: 969; height: 649
            T { x: 32; y: 32; text: win.infoTitle; font.pixelSize: 30; font.bold: true }
            T { x: 32; y: 90; color: "#b9a6dc"; text: "Bu bölüm henüz geliştirilmedi." }
        }

        // Right column
        Panel { x: 1322; y: 80; width: 336; height: 331
            T { x: 16; y: 18; text: "Arkadaşların"; font.pixelSize: 18; font.bold: true }
            T { x: 16; y: 70; text: "Arkadaş sistemi henüz hazır değil."; color: "#b9a6dc" } }
        Panel { x: 1322; y: 426; width: 336; height: 200
            T { x: 16; y: 16; text: "Birlikte Dinle Odası"; font.bold: true }
            T { x: 16; y: 60; text: "Aktif oda yok."; color: "#b9a6dc" }
            Btn { x: 92; y: 146; width: 162; height: 36; text: "Odaya Katıl →"; onClicked: win.soon() } }
        Panel { x: 1322; y: 635; width: 336; height: 110
            T { x: 16; y: 10; text: "Hızlı Erişim"; font.bold: true }
            Row { x: 12; y: 40; spacing: 10
                Repeater { model: ["Radyo", "İndirilen", "Favoriler", "Oyun"]
                    delegate: Btn { required property string modelData; width: 70; height: 58; radius: 10; text: modelData
                        onClicked: modelData === "Favoriler" ? win.show("fav") : win.soon() } } } }

        // Player bar
        Panel { x: 12; y: 752; width: 1648; height: 87
            Image { x: 18; y: 12; width: 64; height: 64; source: "../assets/card0.png" }
            T { x: 98; y: 22; width: 225; text: player.title || "Şarkı seçilmedi"; font.pixelSize: 17; font.bold: true }
            T { x: 98; y: 52; width: 225; text: player.error || player.artist || "Yerel dosya"; color: "#b9a6dc"; font.pixelSize: 13 }
            Btn { x: 327; y: 22; text: player.favorite ? "♥" : "♡"; onClicked: player.toggleFavorite() }
            Slider { x: 392; y: 24; width: 336; to: Math.max(1, player.duration); value: player.position; onMoved: player.seek(value) }
            T { x: 398; y: 56; text: win.time(player.position); font.pixelSize: 13 }
            T { x: 690; y: 56; text: win.time(player.duration); font.pixelSize: 13 }
            Btn { x: 772; y: 22; text: "⤮"; on: player.shuffle; onClicked: player.shuffle = !player.shuffle }
            Btn { x: 842; y: 22; text: "|◀"; onClicked: player.previous() }
            Btn { x: 909; y: 16; width: 56; height: 56; on: true; text: player.playing ? "❚❚" : "▶"; onClicked: player.toggle() }
            Btn { x: 989; y: 22; text: "▶|"; onClicked: player.next() }
            Btn { x: 1055; y: 22; text: player.repeat === 2 ? "↻1" : "↻"; on: player.repeat > 0; onClicked: player.repeat = player.repeat + 1 }
            T { x: 1185; y: 34; text: "Ses" }
            Slider { x: 1220; y: 24; width: 125; value: player.volume; onMoved: player.volume = value }
            Btn { x: 1362; y: 22; width: 70; text: "Liste"; onClicked: win.show("recent") }
            Btn { x: 1440; y: 22; width: 70; text: "Sözler"; onClicked: words.open() }
            Btn { x: 1518; y: 22; text: "⤢"; onClicked: win.visibility = win.visibility === Window.FullScreen ? Window.Windowed : Window.FullScreen }
        }
        Panel { x: 24; y: 845; width: 312; height: 86
            T { x: 16; y: 10; text: "Müzik Kaynakları"; font.bold: true }
            Row { x: 12; y: 40; spacing: 6
                Btn { width: 100; height: 36; text: "YouTube"; onClicked: win.soon() }
                Btn { width: 90; height: 36; text: "Spotify"; onClicked: win.soon() }
                Btn { width: 90; height: 36; text: "Yerel"; on: true; onClicked: folder.open() } } }
        Panel { x: 406; y: 852; width: 760; height: 76
            T { x: 180; y: 16; text: "★ Yeni Özellik: Oda Sistemi!  (yakında)"; font.bold: true }
            T { x: 180; y: 44; text: "Arkadaşlarınla aynı şarkıyı birlikte dinle." }
            Btn { x: 575; y: 18; width: 130; height: 40; text: "Dene →"; onClicked: win.soon() } }
        Panel { x: 1228; y: 845; width: 430; height: 86
            T { x: 20; y: 12; text: "Tema Seçenekleri"; font.bold: true }
            Row { x: 20; y: 44; spacing: 10
                Repeater { model: ["#8b22e8", "#2447e8", "#e81ca8", "#f0553d", "#b89416", "#0fa66a"]
                    delegate: Rectangle { required property string modelData; width: 26; height: 26; radius: 13; color: modelData
                        border.color: "white"; border.width: player.accent === modelData ? 2 : 0
                        MouseArea { anchors.fill: parent; onClicked: player.accent = parent.modelData } } }
                Btn { width: 30; height: 28; text: "+"; onClicked: picker.open() } } }
        ColorDialog { id: picker; onAccepted: player.accent = selectedColor.toString() }
        T { id: toast; anchors.horizontalCenter: parent.horizontalCenter; y: 725; color: "#ffd36b"
            Timer { id: hide; interval: 2000; onTriggered: toast.text = "" } }

        // Mandatory Discord sign-in
        Rectangle { anchors.fill: parent; color: "#10041f"; visible: !auth.loggedIn
            MouseArea { anchors.fill: parent; hoverEnabled: true }
            Image { x: 30; y: 100; width: 760; height: 731; source: "../assets/login.png" }
            Image { x: 36; y: 30; width: 56; height: 56; source: "../assets/sonara.png" }
            T { x: 106; y: 40; text: "Sonara"; font.pixelSize: 28; font.bold: true }
            Panel { x: 850; y: 170; width: 740; height: 600
                Image { x: 300; y: 40; width: 140; height: 140; source: "../assets/sonara.png"
                    SequentialAnimation on scale { loops: Animation.Infinite
                        NumberAnimation { to: 1.08; duration: 1200; easing.type: Easing.InOutSine }
                        NumberAnimation { to: 1.0; duration: 1200; easing.type: Easing.InOutSine } } }
                Column { width: parent.width; y: 215; spacing: 24
                    T { anchors.horizontalCenter: parent.horizontalCenter; text: "Discord ile Giriş Yap"; font.pixelSize: 36; font.bold: true }
                    T { anchors.horizontalCenter: parent.horizontalCenter; text: "Sonara'ya devam etmek için Discord hesabınla giriş yap."; font.pixelSize: 18 }
                    T { anchors.horizontalCenter: parent.horizontalCenter; color: "#b9a6dc"
                        text: "✓  Profil bilgilerin alınır\n✓  Dinlediğin müzik Discord'da görünebilir\n✓  Şifren Sonara'ya verilmez"; font.pixelSize: 17 }
                    Btn { anchors.horizontalCenter: parent.horizontalCenter; width: 420; height: 56; on: true; enabled: !auth.busy
                        text: auth.busy ? "Tarayıcıda onay bekleniyor..." : "Discord ile Giriş Yap →"; onClicked: auth.login() }
                    T { anchors.horizontalCenter: parent.horizontalCenter; text: auth.error; color: "#ff9aa8" }
                }
            }
        }
        DropArea { anchors.fill: parent; enabled: auth.loggedIn
            onDropped: (drop) => { if (drop.hasUrls) { player.addFiles(drop.urls); win.show("all") } } }
    }
    Connections { target: auth; ignoreUnknownSignals: true
        function onChanged() { if (!auth.loggedIn) { player.stop(); settings.close(); words.close() } } }
    Dialog { id: settings; anchors.centerIn: parent; title: "Ayarlar"; standardButtons: Dialog.Close
        Column { spacing: 10
            Label { text: auth.username + "\nID: " + auth.userId }
            CheckBox { text: "Dinlediğimi Discord profilimde göster"; checked: presence.enabled
                       onToggled: presence.enabled = checked }
            Label { text: "Rich Presence: " + presence.status }
            Button { text: "Discord'dan çıkış yap"; onClicked: auth.logout() } } }
    Dialog { id: words; anchors.centerIn: parent; width: 500; height: 500; title: "Şarkı sözleri"; standardButtons: Dialog.Close
        ScrollView { anchors.fill: parent
            Label { width: 450; wrapMode: Text.Wrap; text: player.lyrics || "Şarkıyla aynı adlı .lrc veya .txt dosyası bulunamadı." } } }
}
