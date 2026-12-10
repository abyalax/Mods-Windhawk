// ==WindhawkModSettings==
/*
- taskbarMode: windows
  $name: Taskbar
  $name:pt-BR: Barra de tarefas
  $name:zh-CN: 任务栏
  $name:de-DE: Taskleiste
  $name:es: Barra de tareas
  $name:ru-RU: Панель задач
  $name:ja-JP: タスクバー
  $name:vi-VN: "Thanh tác vụ"
  $name:fr-FR: "Barre des tâches"
  $name:tr-TR: "Görev çubuğu"
  $name:ko-KR: "작업 표시줄"
  $name:id-ID: "Bilah tugas"
  $name:pl-PL: "Pasek zadań"
  $name:th-TH: "ทาสก์บาร์"
  $name:zh-TW: "工作列"
  $description: What happens to the Windows taskbar. The dock is for Windows 11 only, and Windows 10 isn't supported. Each group below says which of these it applies to
  $description:pt-BR: O que acontece com a barra de tarefas do Windows. A dock é só para o Windows 11, e o Windows 10 não é suportado. Cada grupo abaixo diz para quais destas opções ele vale
  $description:zh-CN: Windows 任务栏的样子。程序坞仅适用于 Windows 11，不支持 Windows 10。下面每个分组都会说明它适用于哪些选项
  $description:de-DE: Was mit der Windows-Taskleiste passiert. Das Dock gibt es nur unter Windows 11, Windows 10 wird nicht unterstützt. Jede Gruppe unten sagt, auf welche Optionen sie sich bezieht
  $description:es: Qué pasa con la barra de tareas de Windows. El dock es solo para Windows 11, y Windows 10 no es compatible. Cada grupo de abajo indica a cuáles de estas opciones se aplica
  $description:ru-RU: Что происходит с панелью задач Windows. Док работает только в Windows 11, Windows 10 не поддерживается. В каждой группе ниже указано, к каким из этих вариантов она относится
  $description:ja-JP: Windows のタスクバーの動作です。Dock は Windows 11 専用で、Windows 10 はサポートされていません。以下の各グループには、どの選択肢に適用されるかが書かれています
  $description:vi-VN: "Chọn cách hiển thị thanh tác vụ Windows. Dock chỉ dành cho Windows 11, không hỗ trợ Windows 10. Mỗi nhóm cài đặt bên dưới ghi rõ chế độ được áp dụng"
  $description:fr-FR: "Ce qui arrive à la barre des tâches Windows. Le dock est réservé à Windows 11, et Windows 10 n'est pas pris en charge. Chaque groupe ci-dessous indique à quels choix il s'applique"
  $description:tr-TR: "Windows görev çubuğuna ne olacağı. Dock yalnızca Windows 11 içindir; Windows 10 desteklenmez. Aşağıdaki her grup bunlardan hangisine uygulandığını belirtir"
  $description:ko-KR: "Windows 작업 표시줄을 어떻게 할지 정해요. Dock은 Windows 11 전용이며 Windows 10은 지원하지 않아요. 아래 각 그룹에는 이 중 어디에 적용되는지 적혀 있어요"
  $description:id-ID: "Apa yang terjadi pada bilah tugas Windows. Dok hanya untuk Windows 11, dan Windows 10 tidak didukung. Setiap grup di bawah menyebutkan pilihan mana yang berlaku"
  $description:pl-PL: "Co dzieje się z paskiem zadań Windows. Dock jest tylko dla Windows 11, a Windows 10 nie jest obsługiwany. Każda grupa poniżej mówi, do których z tych opcji się odnosi"
  $description:th-TH: "สิ่งที่จะเกิดกับทาสก์บาร์ของ Windows โดย Dock ใช้ได้เฉพาะ Windows 11 และไม่รองรับ Windows 10 แต่ละกลุ่มด้านล่างจะบอกว่าใช้กับตัวเลือกใด"
  $description:zh-TW: "Windows 工作列的樣式。Dock 僅適用於 Windows 11，不支援 Windows 10。下方每個群組都會說明它適用於哪些選項"
  $options:
  - dock: "Dock: compact and floating, see-through, like on macOS"
  - windowsTransparent: "Windows taskbar, transparent: only the apps, with a soft shadow, hiding itself"
  - windowsApps: "Windows taskbar, only the apps (the island shows the rest)"
  - windows: "Windows taskbar, unchanged (to use other taskbar mods)"
  $options:pt-BR:
  - dock: "Dock: compacta e flutuante, transparente, como no macOS"
  - windowsTransparent: "Barra do Windows transparente: só os apps, com uma sombra suave, se escondendo sozinha"
  - windowsApps: "Barra do Windows só com os apps (a ilha mostra o resto)"
  - windows: "Barra do Windows sem mudanças (para usar outros mods de barra)"
  $options:zh-CN:
  - dock: "程序坞：紧凑、悬浮、半透明，像 macOS 一样"
  - windowsTransparent: "Windows 任务栏，透明：只显示应用，带柔和阴影，会自动隐藏"
  - windowsApps: "Windows 任务栏，只显示应用（其余由灵动岛显示）"
  - windows: "Windows 任务栏，不做更改（可与其他任务栏 mod 一起使用）"
  $options:de-DE:
  - dock: "Dock: kompakt und schwebend, durchsichtig, wie unter macOS"
  - windowsTransparent: "Windows-Taskleiste, transparent: nur die Apps, mit weichem Schatten, blendet sich selbst aus"
  - windowsApps: "Windows-Taskleiste, nur die Apps (die Insel zeigt den Rest)"
  - windows: "Windows-Taskleiste, unverändert (für die Nutzung anderer Taskleisten-Mods)"
  $options:es:
  - dock: "Dock: compacto y flotante, transparente, como en macOS"
  - windowsTransparent: "Barra de tareas de Windows, transparente: solo las apps, con una sombra suave, se oculta sola"
  - windowsApps: "Barra de tareas de Windows, solo las apps (la isla muestra el resto)"
  - windows: "Barra de tareas de Windows, sin cambios (para usar otros mods de la barra de tareas)"
  $options:ru-RU:
  - dock: "Док: компактный и плавающий, прозрачный, как в macOS"
  - windowsTransparent: "Панель задач Windows, прозрачная: только приложения, с мягкой тенью, скрывается сама"
  - windowsApps: "Панель задач Windows, только приложения (остальное показывает остров)"
  - windows: "Панель задач Windows, без изменений (для других модов панели задач)"
  $options:ja-JP:
  - dock: "Dock: コンパクトで浮かぶ透明なバー（macOS のように）"
  - windowsTransparent: "Windows タスクバー、透明: アプリのみ、やわらかい影付きで自動的に隠れる"
  - windowsApps: "Windows タスクバー、アプリのみ（その他はアイランドが表示）"
  - windows: "Windows タスクバー、変更なし（他のタスクバー Mod 用）"
  $options:vi-VN:
  - dock: "Dock: nhỏ gọn, nổi và trong suốt theo phong cách macOS"
  - windowsTransparent: "Thanh tác vụ Windows trong suốt: chỉ hiện ứng dụng, kèm bóng đổ nhẹ và tự động ẩn"
  - windowsApps: "Thanh tác vụ Windows chỉ hiện ứng dụng: đồng hồ và khay hệ thống chuyển lên Island"
  - windows: "Giữ nguyên thanh tác vụ Windows: dùng chung với các mod thanh tác vụ khác"
  $options:fr-FR:
  - dock: "Dock : compact et flottant, transparent, comme sur macOS"
  - windowsTransparent: "Barre des tâches Windows, transparente : seulement les apps, avec une ombre douce, qui se masque"
  - windowsApps: "Barre des tâches Windows, seulement les apps (l'île affiche le reste)"
  - windows: "Barre des tâches Windows, inchangée (pour utiliser d'autres mods de barre des tâches)"
  $options:tr-TR:
  - dock: "Dock: macOS'taki gibi kompakt, yüzen, yarı saydam"
  - windowsTransparent: "Windows görev çubuğu, saydam: yalnızca uygulamalar, yumuşak bir gölgeyle, kendini gizler"
  - windowsApps: "Windows görev çubuğu, yalnızca uygulamalar (geri kalanı adada görünür)"
  - windows: "Windows görev çubuğu, değiştirilmemiş (diğer görev çubuğu modlarını kullanmak için)"
  $options:ko-KR:
  - dock: "Dock: macOS처럼 작고 떠 있는 반투명 Dock"
  - windowsTransparent: "Windows 작업 표시줄, 투명: 앱만 표시하고 부드러운 그림자가 있으며 자동으로 숨겨져요"
  - windowsApps: "Windows 작업 표시줄, 앱만 표시 (나머지는 아일랜드가 보여줘요)"
  - windows: "Windows 작업 표시줄, 변경 없음 (다른 작업 표시줄 모드를 쓸 때)"
  $options:id-ID:
  - dock: "Dok: ringkas dan mengambang, tembus pandang, seperti di macOS"
  - windowsTransparent: "Bilah tugas Windows, transparan: hanya aplikasi, dengan bayangan lembut, menyembunyikan diri"
  - windowsApps: "Bilah tugas Windows, hanya aplikasi (pulau menampilkan sisanya)"
  - windows: "Bilah tugas Windows, tanpa perubahan (untuk memakai mod bilah tugas lain)"
  $options:pl-PL:
  - dock: "Dock: kompaktowy i pływający, przezroczysty, jak w macOS"
  - windowsTransparent: "Pasek zadań Windows, przezroczysty: tylko aplikacje, z delikatnym cieniem, sam się chowa"
  - windowsApps: "Pasek zadań Windows, tylko aplikacje (wyspa pokazuje resztę)"
  - windows: "Pasek zadań Windows, bez zmian (do używania innych modów paska zadań)"
  $options:th-TH:
  - dock: "Dock: กะทัดรัด ลอยอยู่ โปร่งใส แบบ macOS"
  - windowsTransparent: "ทาสก์บาร์ Windows แบบโปร่งใส: แสดงเฉพาะแอป มีเงานุ่ม และซ่อนตัวเอง"
  - windowsApps: "ทาสก์บาร์ Windows แสดงเฉพาะแอป (เกาะแสดงส่วนที่เหลือ)"
  - windows: "ทาสก์บาร์ Windows ไม่เปลี่ยนแปลง (เพื่อใช้ม็อดทาสก์บาร์อื่น)"
  $options:zh-TW:
  - dock: "Dock：精簡、浮動、半透明，像 macOS 一樣"
  - windowsTransparent: "Windows 工作列，透明：只顯示應用程式，帶柔和陰影，會自動隱藏"
  - windowsApps: "Windows 工作列，只顯示應用程式（其餘由動態島顯示）"
  - windows: "Windows 工作列，維持原樣（可搭配其他工作列模組使用）"
- windowsHideTray: false
  $name: Hide the Windows taskbar's clock and tray (with the island)
  $name:pt-BR: Esconder o relógio e a bandeja da barra do Windows (com a ilha)
  $name:zh-CN: 隐藏 Windows 任务栏的时钟和托盘（灵动岛开启时）
  $name:de-DE: Uhr und Infobereich der Windows-Taskleiste ausblenden (mit der Insel)
  $name:es: Ocultar el reloj y la bandeja de la barra de tareas de Windows (con la isla)
  $name:ru-RU: Скрыть часы и область уведомлений панели задач Windows (вместе с островом)
  $name:ja-JP: Windows タスクバーの時計とトレイを非表示（アイランドと併用）
  $name:vi-VN: "Ẩn đồng hồ và khay hệ thống của Windows khi bật Island"
  $name:fr-FR: "Masquer l'horloge et la zone de notification de la barre des tâches Windows (avec l'île)"
  $name:tr-TR: "Windows görev çubuğunun saatini ve tepsisini gizle (ada ile)"
  $name:ko-KR: "Windows 작업 표시줄의 시계와 트레이 숨기기 (아일랜드와 함께)"
  $name:id-ID: "Sembunyikan jam dan tray bilah tugas Windows (dengan pulau)"
  $name:pl-PL: "Ukryj zegar i obszar powiadomień paska zadań Windows (z wyspą)"
  $name:th-TH: "ซ่อนนาฬิกาและถาดระบบของทาสก์บาร์ Windows (เมื่อใช้เกาะ)"
  $name:zh-TW: "隱藏 Windows 工作列的時鐘和系統匣（開啟動態島時）"
  $description: Only for the "Windows taskbar, unchanged" choice with the island at the top on. The island already shows the clock and the tray icons, so they don't show twice. The rest of the taskbar (and what other taskbar mods do to it) stays as it is. The other Windows taskbar choices hide them already
  $description:pt-BR: Só para a opção "Barra do Windows sem mudanças" com a ilha no topo ligada. A ilha já mostra o relógio e os ícones da bandeja, então eles não aparecem duas vezes. O resto da barra (e o que outros mods de barra fazem nela) fica como está. As outras opções da barra do Windows já escondem os dois
  $description:zh-CN: 仅适用于"Windows 任务栏，不做更改"选项，并且顶部灵动岛开启时。灵动岛已经显示了时钟和托盘图标，这样就不会重复显示。任务栏的其余部分（以及其他任务栏 mod 对它的修改）保持不变。其他 Windows 任务栏选项已经会隐藏它们
  $description:de-DE: Nur für die Auswahl "Windows-Taskleiste, unverändert" bei eingeschalteter Insel oben. Die Insel zeigt bereits Uhr und Infobereich-Symbole, damit sie nicht doppelt erscheinen. Der Rest der Taskleiste (und was andere Taskleisten-Mods damit machen) bleibt unverändert. Bei den anderen Windows-Taskleisten-Optionen sind sie schon ausgeblendet
  $description:es: Solo para la opción "Barra de tareas de Windows, sin cambios" con la isla arriba activada. La isla ya muestra el reloj y los iconos de la bandeja, así que no aparecen dos veces. El resto de la barra de tareas (y lo que otros mods le hagan) queda como está. Las otras opciones de barra de tareas de Windows ya los ocultan
  $description:ru-RU: Только для варианта «Панель задач Windows, без изменений» при включённом острове вверху. Остров уже показывает часы и значки области уведомлений, поэтому они не дублируются. Остальная панель задач (и то, что с ней делают другие моды панели задач) остаётся как есть. Другие варианты панели задач Windows их уже скрывают
  $description:ja-JP: 上部のアイランドがオンのときの「Windows タスクバー、変更なし」専用です。アイランドが時計とトレイ アイコンをすでに表示するため、二重には表示されません。タスクバーのそれ以外の部分（および他のタスクバー Mod による変更）はそのままです。他の Windows タスクバーの選択肢では、すでに非表示になります
  $description:vi-VN: "Chỉ áp dụng khi chọn “Giữ nguyên thanh tác vụ Windows” và bật Island. Đồng hồ và khay hệ thống đã có trên Island nên được ẩn khỏi thanh tác vụ để tránh trùng lặp. Các thành phần còn lại và tùy chỉnh từ mod khác được giữ nguyên. Các chế độ thanh tác vụ khác đã tự ẩn hai thành phần này"
  $description:fr-FR: "Uniquement pour le choix \"Barre des tâches Windows, inchangée\" avec l'île en haut activée. L'île affiche déjà l'horloge et les icônes de la zone de notification ; elles ne s'affichent donc pas en double. Le reste de la barre des tâches (et ce que d'autres mods lui font) reste tel quel. Les autres choix de barre des tâches Windows les masquent déjà"
  $description:tr-TR: "Yalnızca üstte ada açıkken \"Windows görev çubuğu, değiştirilmemiş\" seçeneği için. Ada saati ve sistem tepsisi simgelerini zaten gösterir, bu yüzden iki kez görünmezler. Görev çubuğunun geri kalanı (ve diğer görev çubuğu modlarının ona yaptıkları) olduğu gibi kalır. Diğer Windows görev çubuğu seçenekleri bunları zaten gizler"
  $description:ko-KR: "상단 아일랜드가 켜진 상태에서 \"Windows 작업 표시줄, 변경 없음\"을 고른 경우에만 적용돼요. 아일랜드가 이미 시계와 트레이 아이콘을 보여주므로 두 번 나타나지 않아요. 작업 표시줄의 나머지(그리고 다른 작업 표시줄 모드가 바꾼 것)는 그대로 남아요. 다른 Windows 작업 표시줄 선택은 이미 이들을 숨겨요"
  $description:id-ID: "Hanya untuk pilihan \"Bilah tugas Windows, tanpa perubahan\" dengan pulau di atas aktif. Pulau sudah menampilkan jam dan ikon tray, jadi keduanya tidak tampil dua kali. Bagian lain bilah tugas (dan apa yang dilakukan mod bilah tugas lain padanya) tetap seperti apa adanya. Pilihan bilah tugas Windows lainnya sudah menyembunyikannya"
  $description:pl-PL: "Tylko dla opcji „Pasek zadań Windows, bez zmian” z włączoną wyspą u góry. Wyspa pokazuje już zegar i ikony obszaru powiadomień, więc nie pojawiają się dwa razy. Reszta paska zadań (i to, co robią z nim inne mody) zostaje bez zmian. Pozostałe opcje paska zadań Windows już je ukrywają"
  $description:th-TH: "เฉพาะตัวเลือก \"ทาสก์บาร์ Windows ไม่เปลี่ยนแปลง\" ที่เปิดเกาะด้านบนไว้ เกาะแสดงนาฬิกาและไอคอนถาดระบบอยู่แล้ว จึงไม่แสดงซ้ำ ส่วนอื่นของทาสก์บาร์ (และสิ่งที่ม็อดทาสก์บาร์อื่นทำ) ยังคงเหมือนเดิม ตัวเลือกทาสก์บาร์ Windows แบบอื่นซ่อนไว้อยู่แล้ว"
  $description:zh-TW: "僅適用於「Windows 工作列，維持原樣」選項，且頂端動態島已開啟時。動態島已經會顯示時鐘和系統匣圖示，這樣就不會重複顯示。工作列的其餘部分（以及其他工作列模組對它的修改）維持不變。其他 Windows 工作列選項已經會隱藏它們"
- showIsland: true
  $name: Island at the top
  $name:pt-BR: Ilha no topo
  $name:zh-CN: 顶部灵动岛
  $name:de-DE: Insel oben
  $name:es: Isla arriba
  $name:ru-RU: Остров вверху
  $name:ja-JP: 上部のアイランド
  $name:vi-VN: "Island ở cạnh trên"
  $name:fr-FR: "Île en haut"
  $name:tr-TR: "Üstteki ada"
  $name:ko-KR: "상단 아일랜드"
  $name:id-ID: "Pulau di atas"
  $name:pl-PL: "Wyspa u góry"
  $name:th-TH: "เกาะที่ด้านบน"
  $name:zh-TW: "頂端動態島"
  $description: The clock, the control center, notifications, what's playing and the other apps' tray icons, at the top of the screen. Its own options (style, colors, what it shows) are in it (right-click the island, then click the gear that comes out under it)
  $description:pt-BR: O relógio, a central de controle, as notificações, o que está tocando e os ícones dos outros apps, no topo da tela. As opções dela (estilo, cores, o que ela mostra) ficam nela mesma (clique com o botão direito na ilha e depois na engrenagem que sai embaixo dela)
  $description:zh-CN: 时钟、控制中心、通知、正在播放的内容和其他应用的托盘图标，显示在屏幕顶部。它自己的选项（样式、颜色、显示内容）在它里面（右键点击灵动岛，再点击下方出现的齿轮）
  $description:de-DE: Die Uhr, das Kontrollzentrum, Benachrichtigungen, die Wiedergabe und die Infobereich-Symbole anderer Apps, am oberen Bildschirmrand. Ihre eigenen Optionen (Stil, Farben, Anzeigen) stehen in ihr selbst (Rechtsklick auf die Insel, dann auf das Zahnrad klicken, das darunter erscheint)
  $description:es: El reloj, el centro de control, las notificaciones, lo que suena y los iconos de la bandeja de otras apps, en la parte superior de la pantalla. Sus propias opciones (estilo, colores, qué muestra) están en ella misma (clic derecho en la isla y luego clic en el engranaje que sale debajo)
  $description:ru-RU: Часы, центр управления, уведомления, воспроизводимое и значки области уведомлений других приложений вверху экрана. Его собственные параметры (стиль, цвета, что показывать) находятся в нём (щёлкните остров правой кнопкой, затем шестерёнку, появившуюся под ним)
  $description:ja-JP: 時計、コントロール センター、通知、再生中のもの、他のアプリのトレイ アイコンを画面の上部に表示します。専用のオプション（スタイル、色、表示内容）はアイランド自体にあります（アイランドを右クリックし、下に表示される歯車をクリック）
  $description:vi-VN: "Hiện đồng hồ, Trung tâm điều khiển, thông báo, nội dung đang phát và biểu tượng khay hệ thống ở cạnh trên màn hình. Để chỉnh kiểu dáng, màu sắc và các mục hiển thị, bấm chuột phải vào Island rồi bấm biểu tượng bánh răng bên dưới"
  $description:fr-FR: "L'horloge, le centre de contrôle, les notifications, la lecture en cours et les icônes de la zone de notification des autres apps, en haut de l'écran. Ses propres options (style, couleurs, ce qu'elle affiche) s'y trouvent (clic droit sur l'île, puis clic sur l'engrenage qui sort en dessous)"
  $description:tr-TR: "Saat, denetim merkezi, bildirimler, Şimdi çalan ve diğer uygulamaların sistem tepsisi simgeleri, ekranın üstünde. Kendi seçenekleri (stil, renkler, nelerin gösterileceği) adanın içindedir (adaya sağ tıklayın, sonra altında çıkan dişliye tıklayın)"
  $description:ko-KR: "시계, 제어 센터, 알림, 재생 중, 다른 앱의 트레이 아이콘을 화면 상단에 표시해요. 아일랜드의 자체 옵션(스타일, 색, 표시할 항목)은 아일랜드 안에 있어요(아일랜드를 우클릭한 다음 아래에 나타나는 톱니바퀴를 클릭하세요)"
  $description:id-ID: "Jam, pusat kontrol, notifikasi, pemutaran, dan ikon tray aplikasi lain, di bagian atas layar. Opsinya sendiri (gaya, warna, apa yang ditampilkan) ada di dalamnya (klik kanan pulau, lalu klik roda gigi yang muncul di bawahnya)"
  $description:pl-PL: "Zegar, centrum sterowania, powiadomienia, odtwarzane multimedia i ikony innych aplikacji z obszaru powiadomień, u góry ekranu. Jej własne opcje (styl, kolory, co pokazuje) są w niej (kliknij wyspę prawym przyciskiem, a potem koło zębate, które pojawi się pod nią)"
  $description:th-TH: "นาฬิกา ศูนย์ควบคุม การแจ้งเตือน สิ่งที่กำลังเล่น และไอคอนถาดระบบของแอปอื่นๆ ที่ด้านบนของหน้าจอ ตัวเลือกของเกาะเอง (สไตล์ สี สิ่งที่แสดง) อยู่ในตัวเกาะ (คลิกขวาที่เกาะ แล้วคลิกรูปเฟืองที่ปรากฏด้านล่าง)"
  $description:zh-TW: "時鐘、控制中心、通知、正在播放的內容和其他應用程式的系統匣圖示，顯示在螢幕頂端。它自己的選項（樣式、顏色、顯示內容）在它裡面（在動態島上按右鍵，再點選下方出現的齒輪）"
- calendarIcs: [""]
  $name: Calendar agendas (.ics)
  $name:pt-BR: Agendas do calendário (.ics)
  $name:zh-CN: 日历订阅（.ics）
  $name:de-DE: Kalender-Abos (.ics)
  $name:es: Agendas del calendario (.ics)
  $name:ru-RU: Календари (.ics)
  $name:ja-JP: カレンダーの登録 (.ics)
  $name:vi-VN: "Lịch liên kết (.ics)"
  $name:fr-FR: "Agendas du calendrier (.ics)"
  $name:tr-TR: "Takvimler (.ics)"
  $name:ko-KR: "추가 캘린더 (.ics)"
  $name:id-ID: "Agenda kalender (.ics)"
  $name:pl-PL: "Agendy kalendarza (.ics)"
  $name:th-TH: "วาระปฏิทิน (.ics)"
  $name:zh-TW: "行事曆訂閱（.ics）"
  $description: Links (https) or paths of .ics calendars, like Google Calendar's "Secret address in iCal format". Their events show in the island's calendar, read only, in each agenda's color (chosen in the calendar, where agendas can also be added)
  $description:pt-BR: Links (https) ou caminhos de agendas .ics, como o "Endereço secreto no formato iCal" do Google Agenda. Os eventos aparecem no calendário da ilha, só para leitura, na cor de cada agenda (escolhida no calendário, onde também dá para adicionar agendas)
  $description:zh-CN: .ics 日历的链接（https）或路径，例如 Google 日历的“iCal 格式的私密地址”。其中的事件以只读方式显示在灵动岛的日历中，使用各自的颜色（在日历中选择，也可以在日历中添加订阅）
  $description:de-DE: Links (https) oder Pfade von .ics-Kalendern, wie die "Geheime Adresse im iCal-Format" von Google Kalender. Ihre Termine erscheinen im Kalender der Insel, nur lesbar, in der Farbe des jeweiligen Kalenders (im Kalender wählbar, wo sich auch Kalender hinzufügen lassen)
  $description:es: Enlaces (https) o rutas de calendarios .ics, como la "Dirección secreta en formato iCal" de Google Calendar. Sus eventos aparecen en el calendario de la isla, solo lectura, con el color de cada agenda (se elige en el calendario, donde también se pueden añadir agendas)
  $description:ru-RU: Ссылки (https) или пути к календарям .ics, например «Закрытый адрес в формате iCal» Google Календаря. Их события показываются в календаре острова только для чтения, цветом каждого календаря (выбирается в календаре, где их можно и добавить)
  $description:ja-JP: .ics カレンダーのリンク (https) またはパス（Google カレンダーの「iCal 形式の非公開アドレス」など）。そのイベントはアイランドのカレンダーに読み取り専用で、カレンダーごとの色で表示されます（色の選択と追加はカレンダー内で行います）
  $description:vi-VN: "Thêm liên kết HTTPS hoặc đường dẫn tệp lịch .ics, chẳng hạn “Địa chỉ bí mật ở định dạng iCal” của Google Calendar. Sự kiện được hiển thị ở chế độ chỉ đọc, theo màu của từng lịch. Bạn cũng có thể thêm lịch và chọn màu trong bảng lịch của Island"
  $description:fr-FR: "Liens (https) ou chemins de calendriers .ics, comme l'\"Adresse secrète au format iCal\" de Google Calendar. Leurs événements s'affichent dans le calendrier de l'île, en lecture seule, dans la couleur de chaque agenda (choisie dans le calendrier, où l'on peut aussi ajouter des agendas)"
  $description:tr-TR: "Google Calendar'ın \"iCal biçimindeki gizli adres\"i gibi .ics takvimlerinin bağlantıları (https) veya yolları. Etkinlikleri adanın takviminde, salt okunur ve her takvimin renginde görünür (renk takvimde seçilir, takvimler de orada eklenebilir)"
  $description:ko-KR: "Google Calendar의 \"iCal 형식의 비공개 주소\" 같은 .ics 캘린더의 링크(https) 또는 경로예요. 이 캘린더의 일정은 아일랜드 캘린더에 읽기 전용으로, 캘린더마다 다른 색으로 표시돼요(색은 아일랜드 캘린더에서 고르며, 거기서 캘린더를 추가할 수도 있어요)"
  $description:id-ID: "Tautan (https) atau jalur kalender .ics, seperti \"Alamat rahasia dalam format iCal\" dari Google Kalender. Acaranya tampil di kalender pulau, hanya baca, dengan warna masing-masing agenda (dipilih di kalender, tempat agenda juga bisa ditambahkan)"
  $description:pl-PL: "Linki (https) lub ścieżki kalendarzy .ics, jak „Tajny adres w formacie iCal” z Kalendarza Google. Ich wydarzenia pojawiają się w kalendarzu wyspy, tylko do odczytu, w kolorze każdej agendy (wybieranym w kalendarzu, gdzie można też dodawać agendy)"
  $description:th-TH: "ลิงก์ (https) หรือพาธของปฏิทิน .ics เช่น \"ที่อยู่ลับในรูปแบบ iCal\" ของ Google ปฏิทิน กิจกรรมจะแสดงในปฏิทินของเกาะแบบอ่านอย่างเดียว ตามสีของแต่ละวาระ (เลือกได้ในปฏิทิน ซึ่งเพิ่มวาระได้ด้วย)"
  $description:zh-TW: ".ics 行事曆的連結（https）或路徑，例如 Google 日曆的「iCal 格式的私人網址」。其中的活動會以唯讀方式顯示在動態島的行事曆中，使用各自的顏色（在行事曆中選擇，也可以在行事曆中新增訂閱）"
- hiding:
  - autoHide: false
    $name: Hide the taskbar until the mouse reaches the bottom edge
    $name:pt-BR: Esconder a barra até o mouse chegar na borda de baixo
    $name:zh-CN: 隐藏任务栏，直到鼠标移到底部边缘
    $name:de-DE: Taskleiste ausblenden, bis die Maus den unteren Rand erreicht
    $name:es: Ocultar la barra de tareas hasta que el ratón llegue al borde inferior
    $name:ru-RU: Скрывать панель задач, пока мышь не достигнет нижнего края
    $name:ja-JP: マウスが下端に届くまでタスクバーを隠す
    $name:vi-VN: "Tự động ẩn thanh tác vụ"
    $name:fr-FR: "Masquer la barre des tâches jusqu'à ce que la souris atteigne le bord inférieur"
    $name:tr-TR: "Fare alt kenara ulaşana kadar görev çubuğunu gizle"
    $name:ko-KR: "마우스가 아래쪽 가장자리에 닿을 때까지 작업 표시줄 숨기기"
    $name:id-ID: "Sembunyikan bilah tugas sampai mouse mencapai tepi bawah"
    $name:pl-PL: "Ukrywaj pasek zadań, dopóki mysz nie dotknie dolnej krawędzi"
    $name:th-TH: "ซ่อนทาสก์บาร์จนกว่าเมาส์จะไปถึงขอบล่าง"
    $name:zh-TW: "隱藏工作列，直到滑鼠移到底部邊緣"
    $description: Turns on the Windows auto-hide while the mod is on, and back off when it's turned off (if it was off before), with every choice of "Taskbar" (off by default). The other options of this group need it
    $description:pt-BR: Liga o ocultar automaticamente do Windows enquanto o mod está ativo, e desliga de novo quando ele é desativado (se estava desligado antes), com qualquer opção de "Barra de tarefas" (desligado por padrão). As outras opções deste grupo precisam dela
    $description:zh-CN: mod 启用时打开 Windows 的自动隐藏，mod 关闭时再关掉（如果之前是关闭的），适用于"任务栏"的所有选项（默认关闭）。本组的其他选项需要它
    $description:de-DE: Schaltet das automatische Ausblenden von Windows ein, solange der Mod läuft, und wieder aus, wenn er beendet wird (falls es vorher aus war), bei jeder Auswahl von "Taskleiste" (standardmäßig aus). Die anderen Optionen dieser Gruppe setzen es voraus
    $description:es: Activa el ocultado automático de Windows mientras el mod está activo y lo desactiva al apagarlo (si estaba desactivado antes), con cada opción de "Barra de tareas" (desactivado por defecto). Las demás opciones de este grupo lo necesitan
    $description:ru-RU: Включает автоскрытие Windows, пока мод включён, и снова выключает при его отключении (если раньше было выключено), для любого варианта «Панель задач» (по умолчанию выключено). Остальные параметры этой группы требуют его
    $description:ja-JP: Mod がオンの間は Windows の自動非表示をオンにし、Mod をオフにすると元に戻します（以前オフだった場合）。「タスクバー」のどの選択肢でも使えます（既定ではオフ）。このグループの他のオプションにはこれが必要です
    $description:vi-VN: "Bật chế độ tự động ẩn của Windows khi mod hoạt động và khôi phục trạng thái ban đầu khi tắt mod. Đưa chuột xuống mép dưới màn hình để hiện lại thanh tác vụ. Áp dụng cho mọi chế độ thanh tác vụ, mặc định tắt; các tùy chọn còn lại trong nhóm cần bật mục này"
    $description:fr-FR: "Active le masquage automatique de Windows tant que le mod est actif, et le désactive à l'arrêt du mod (s'il l'était avant), avec chaque choix de \"Barre des tâches\" (désactivé par défaut). Les autres options de ce groupe en ont besoin"
    $description:tr-TR: "Mod açıkken Windows otomatik gizlemeyi açar, mod kapatılınca (önceden kapalıysa) tekrar kapatır; \"Görev çubuğu\" seçeneklerinin hepsiyle çalışır (varsayılan olarak kapalı). Bu grubun diğer seçenekleri buna ihtiyaç duyar"
    $description:ko-KR: "모드가 켜져 있는 동안 Windows 자동 숨기기를 켜고, 모드를 끄면 다시 꺼요(원래 꺼져 있었다면). \"작업 표시줄\"의 모든 선택에 적용돼요(기본값은 꺼짐). 이 그룹의 다른 옵션은 이 옵션이 필요해요"
    $description:id-ID: "Mengaktifkan sembunyi otomatis Windows selama mod aktif, dan menonaktifkannya kembali saat mod dimatikan (jika sebelumnya nonaktif), dengan setiap pilihan \"Bilah tugas\" (nonaktif secara default). Opsi lain di grup ini memerlukannya"
    $description:pl-PL: "Włącza autoukrywanie Windows, gdy mod jest włączony, i wyłącza je po wyłączeniu moda (jeśli wcześniej było wyłączone), przy każdej opcji „Pasek zadań” (domyślnie wyłączone). Pozostałe opcje tej grupy go wymagają"
    $description:th-TH: "เปิดการซ่อนอัตโนมัติของ Windows ขณะที่ม็อดทำงาน และปิดกลับเมื่อปิดม็อด (หากเดิมปิดอยู่) ใช้ได้กับทุกตัวเลือกของ \"ทาสก์บาร์\" (ค่าเริ่มต้นปิด) ตัวเลือกอื่นในกลุ่มนี้ต้องเปิดตัวเลือกนี้"
    $description:zh-TW: "模組啟用時開啟 Windows 的自動隱藏，模組關閉時再關掉（如果之前是關閉的），適用於「工作列」的所有選項（預設關閉）。本群組的其他選項需要它"
  - hideWhen: mouseAway
    $name: When it hides
    $name:pt-BR: Quando esconder
    $name:zh-CN: 何时隐藏
    $name:de-DE: Wann sie sich ausblendet
    $name:es: Cuándo se oculta
    $name:ru-RU: Когда скрывать
    $name:ja-JP: 隠すタイミング
    $name:vi-VN: "Điều kiện tự động ẩn"
    $name:fr-FR: "Quand elle se masque"
    $name:tr-TR: "Ne zaman gizlenir"
    $name:ko-KR: "숨기는 시점"
    $name:id-ID: "Kapan disembunyikan"
    $name:pl-PL: "Kiedy się chowa"
    $name:th-TH: "ซ่อนเมื่อใด"
    $name:zh-TW: "何時隱藏"
    $description: "With \"Mouse away\" (the default) it hides as soon as the mouse leaves it. The others keep it shown on the desktop and hide it only while an app's window is maximized on its monitor, or is over it (maximized ones too); it comes back once the window goes. The mouse at the bottom edge still brings it up. Only for \"Dock\" and \"Windows taskbar, transparent\" (and \"only the apps\" with its option in App icons)"
    $description:pt-BR: "Com \"Mouse longe\" (o padrão) ela se esconde assim que o mouse sai dela. As outras a deixam aparecendo na área de trabalho e só a escondem enquanto a janela de um app está maximizada no monitor dela, ou por cima dela (as maximizadas também); ela volta quando a janela sai. O mouse na borda de baixo continua trazendo ela. Só para \"Dock\" e \"Barra do Windows transparente\" (e \"só com os apps\" com a opção dela em Ícones dos apps)"
    $description:zh-CN: "选择“鼠标离开”（默认）时，鼠标一离开它就隐藏。其他选项让它在桌面上保持显示，只有当某个应用窗口在它所在的显示器上最大化，或盖住它（包括最大化的窗口）时才隐藏；窗口离开后它会回来。鼠标移到底部边缘仍可让它出现。仅适用于\"程序坞\"和\"Windows 任务栏，透明\"（在应用图标中开启其选项时也适用于\"只显示应用\"）"
    $description:de-DE: "Mit \"Maus weg\" (Standard) blendet sie sich aus, sobald die Maus sie verlässt. Die anderen lassen sie auf dem Desktop sichtbar und blenden sie nur aus, solange ein App-Fenster auf ihrem Monitor maximiert ist oder über ihr liegt (maximierte auch); sie kommt zurück, sobald das Fenster weg ist. Die Maus am unteren Rand blendet sie weiterhin ein. Nur für \"Dock\" und \"Windows-Taskleiste, transparent\" (und \"nur die Apps\" mit ihrer Option unter App-Symbole)"
    $description:es: "Con \"Ratón lejos\" (el predeterminado) se oculta en cuanto el ratón sale de ella. Las otras la mantienen visible en el escritorio y solo la ocultan mientras la ventana de una app está maximizada en su monitor, o encima de ella (las maximizadas también); vuelve cuando la ventana se va. El ratón en el borde inferior la sigue mostrando. Solo para \"Dock\" y \"Barra de tareas de Windows, transparente\" (y \"solo las apps\" con su opción en Iconos de apps)"
    $description:ru-RU: "При «Мышь далеко» (по умолчанию) она скрывается, как только мышь уходит с неё. Остальные варианты оставляют её видимой на рабочем столе и скрывают, только пока окно приложения развёрнуто на её мониторе или находится над ней (развёрнутые тоже); она возвращается, когда окно уходит. Мышь у нижнего края по-прежнему вызывает её. Только для «Док» и «Панель задач Windows, прозрачная» (и «только приложения» с её параметром в «Значки приложений»)"
    $description:ja-JP: "「マウスが離れたとき」（既定）では、マウスが離れるとすぐに隠れます。ほかの選択肢では、デスクトップでは表示したままにし、そのモニターでアプリのウィンドウが最大化されているとき、またはウィンドウが重なっているとき（最大化も含む）だけ隠れます。ウィンドウがなくなると戻ります。下端のマウスでは引き続き表示されます。「Dock」と「Windows タスクバー、透明」のみ（アプリのアイコンでオプションをオンにすると「アプリのみ」も）"
    $description:vi-VN: "“Chuột ở ngoài” (mặc định) ẩn thanh tác vụ khi con trỏ rời khỏi thanh. Hai lựa chọn còn lại giữ thanh hiển thị trên màn hình nền và chỉ ẩn khi có cửa sổ phóng to trên cùng màn hình, hoặc khi cửa sổ che vị trí của thanh; thanh hiện lại khi điều kiện đó không còn. Đưa chuột xuống mép dưới vẫn hiện thanh tác vụ. Áp dụng cho Dock và thanh tác vụ trong suốt; chế độ chỉ hiện ứng dụng cần bật thêm tùy chọn tương ứng trong nhóm Biểu tượng ứng dụng"
    $description:fr-FR: "Avec \"Souris éloignée\" (par défaut), elle se masque dès que la souris la quitte. Les autres la gardent affichée sur le bureau et ne la masquent que lorsqu'une fenêtre d'app est agrandie sur son écran, ou passe par-dessus (les fenêtres agrandies aussi) ; elle revient quand la fenêtre part. La souris sur le bord inférieur la fait toujours remonter. Uniquement pour \"Dock\" et \"Barre des tâches Windows, transparente\" (et \"seulement les apps\" avec son option dans Icônes des apps)"
    $description:tr-TR: "\"Fare uzakta\" ile (varsayılan) fare üzerinden ayrılır ayrılmaz gizlenir. Diğerleri masaüstünde görünür kalmasını sağlar ve yalnızca bir uygulama penceresi kendi monitöründe büyütüldüğünde ya da üzerine geldiğinde (büyütülmüşler de dahil) gizler; pencere gidince geri gelir. Fare alt kenarda olunca yine de açılır. Yalnızca \"Dock\" ve \"Windows görev çubuğu, saydam\" için (ve seçeneği Uygulama simgeleri'nde olan \"yalnızca uygulamalar\" için)"
    $description:ko-KR: "\"마우스가 벗어남\"(기본값)이면 마우스가 벗어나자마자 숨겨져요. 나머지는 바탕 화면에서는 계속 표시하고, 앱 창이 해당 모니터에서 최대화되었거나 그 위에 있을 때(최대화된 창 포함)만 숨겨요. 창이 사라지면 다시 나타나요. 마우스를 아래쪽 가장자리에 대면 언제나 나타나요. \"Dock\"과 \"Windows 작업 표시줄, 투명\"에만 적용돼요(앱 아이콘의 옵션을 켠 \"앱만 표시\"도 포함)"
    $description:id-ID: "Dengan \"Mouse menjauh\" (default), bilah disembunyikan begitu mouse meninggalkannya. Pilihan lain membuatnya tetap tampil di desktop dan hanya menyembunyikannya saat jendela aplikasi dimaksimalkan di monitornya, atau berada di atasnya (termasuk yang dimaksimalkan); bilah kembali setelah jendela pergi. Mouse di tepi bawah tetap memunculkannya. Hanya untuk \"Dok\" dan \"Bilah tugas Windows, transparan\" (dan \"hanya aplikasi\" dengan opsinya di Ikon aplikasi)"
    $description:pl-PL: "Przy „Mysz daleko” (domyślnie) chowa się, gdy tylko mysz go opuści. Pozostałe opcje zostawiają go widocznym na pulpicie i chowają tylko wtedy, gdy okno aplikacji jest zmaksymalizowane na jego monitorze lub na niego zachodzi (także zmaksymalizowane); wraca, gdy okno zniknie. Mysz przy dolnej krawędzi nadal go wysuwa. Tylko dla „Dock” i „Pasek zadań Windows, przezroczysty” (oraz „tylko aplikacje” z jego opcją w Ikonach aplikacji)"
    $description:th-TH: "เมื่อเลือก \"เมาส์ออกห่าง\" (ค่าเริ่มต้น) จะซ่อนทันทีที่เมาส์ออกจากทาสก์บาร์ ตัวเลือกอื่นจะแสดงไว้บนเดสก์ท็อป และซ่อนเฉพาะเมื่อหน้าต่างแอปขยายเต็มจอบนหน้าจอนั้น หรืออยู่ทับทาสก์บาร์ (รวมหน้าต่างที่ขยายเต็มจอ) แล้วจะกลับมาเมื่อหน้าต่างไปแล้ว เมาส์ที่ขอบล่างยังเรียกขึ้นมาได้ เฉพาะ \"Dock\" และ \"ทาสก์บาร์ Windows แบบโปร่งใส\" (และ \"แสดงเฉพาะแอป\" เมื่อเปิดตัวเลือกใน ไอคอนแอป)"
    $description:zh-TW: "選擇「滑鼠移開」（預設）時，滑鼠一離開就會隱藏。其他選項會讓它在桌面上保持顯示，只有在某個應用程式視窗於其所在螢幕上最大化，或蓋住它（包括最大化的視窗）時才隱藏；視窗離開後它會回來。滑鼠移到底部邊緣仍可叫出它。僅適用於「Dock」和「Windows 工作列，透明」（在應用程式圖示中開啟其選項時也適用於「只顯示應用程式」）"
    $options:
    - mouseAway: Mouse away
    - maximized: Window maximized
    - windowOver: Window over it
    $options:pt-BR:
    - mouseAway: Mouse longe
    - maximized: Janela maximizada
    - windowOver: Janela por cima
    $options:zh-CN:
    - mouseAway: 鼠标离开
    - maximized: 窗口最大化
    - windowOver: 窗口挡住它
    $options:de-DE:
    - mouseAway: Maus weg
    - maximized: Fenster maximiert
    - windowOver: Fenster darüber
    $options:es:
    - mouseAway: Ratón lejos
    - maximized: Ventana maximizada
    - windowOver: Ventana encima
    $options:ru-RU:
    - mouseAway: Мышь далеко
    - maximized: Окно развёрнуто
    - windowOver: Окно над ней
    $options:ja-JP:
    - mouseAway: マウスが離れたとき
    - maximized: ウィンドウの最大化
    - windowOver: ウィンドウが重なったとき
    $options:vi-VN:
    - mouseAway: "Chuột ở ngoài"
    - maximized: "Cửa sổ phóng to"
    - windowOver: "Cửa sổ che khuất"
    $options:fr-FR:
    - mouseAway: "Souris éloignée"
    - maximized: "Fenêtre agrandie"
    - windowOver: "Fenêtre par-dessus"
    $options:tr-TR:
    - mouseAway: "Fare uzakta"
    - maximized: "Pencere büyütüldü"
    - windowOver: "Üstünde pencere"
    $options:ko-KR:
    - mouseAway: "마우스가 벗어남"
    - maximized: "창이 최대화됨"
    - windowOver: "창이 그 위에 있음"
    $options:id-ID:
    - mouseAway: "Mouse menjauh"
    - maximized: "Jendela dimaksimalkan"
    - windowOver: "Jendela di atasnya"
    $options:pl-PL:
    - mouseAway: "Mysz daleko"
    - maximized: "Okno zmaksymalizowane"
    - windowOver: "Okno nad nim"
    $options:th-TH:
    - mouseAway: "เมาส์ออกห่าง"
    - maximized: "หน้าต่างขยายเต็มจอ"
    - windowOver: "หน้าต่างอยู่ทับ"
    $options:zh-TW:
    - mouseAway: "滑鼠移開"
    - maximized: "視窗最大化"
    - windowOver: "視窗蓋住它"
  - showDelay: 0
    $name: Wait before showing (ms)
    $name:pt-BR: Espera para aparecer (ms)
    $name:zh-CN: 显示前等待（毫秒）
    $name:de-DE: Wartezeit vor dem Einblenden (ms)
    $name:es: Espera antes de mostrar (ms)
    $name:ru-RU: Задержка перед показом (мс)
    $name:ja-JP: 表示までの待ち時間 (ms)
    $name:vi-VN: "Độ trễ trước khi hiện (ms)"
    $name:fr-FR: "Délai avant l'affichage (ms)"
    $name:tr-TR: "Göstermeden önce bekle (ms)"
    $name:ko-KR: "표시 전 대기 시간 (ms)"
    $name:id-ID: "Tunggu sebelum menampilkan (ms)"
    $name:pl-PL: "Opóźnienie pokazania (ms)"
    $name:th-TH: "รอก่อนแสดง (มิลลิวินาที)"
    $name:zh-TW: "顯示前等待（毫秒）"
    $description: How long the mouse has to stay at the bottom edge (0-2000, default 0)
    $description:pt-BR: Quanto tempo o mouse precisa ficar na borda de baixo (0-2000, padrão 0)
    $description:zh-CN: 鼠标需要在底部边缘停留多久（0-2000，默认 0）
    $description:de-DE: Wie lange die Maus am unteren Rand bleiben muss (0-2000, Standard 0)
    $description:es: Cuánto tiempo debe quedarse el ratón en el borde inferior (0-2000, predeterminado 0)
    $description:ru-RU: Как долго мышь должна находиться у нижнего края (0-2000, по умолчанию 0)
    $description:ja-JP: マウスが下端にとどまる必要がある時間（0-2000、既定値 0）
    $description:vi-VN: "Thời gian giữ chuột ở mép dưới trước khi thanh tác vụ hiện lên (0–2000, mặc định 0)"
    $description:fr-FR: "Durée pendant laquelle la souris doit rester sur le bord inférieur (0-2000, par défaut 0)"
    $description:tr-TR: "Farenin alt kenarda ne kadar kalması gerektiği (0-2000, varsayılan 0)"
    $description:ko-KR: "마우스가 아래쪽 가장자리에 머물러야 하는 시간이에요 (0–2000, 기본값 0)"
    $description:id-ID: "Berapa lama mouse harus berada di tepi bawah (0-2000, default 0)"
    $description:pl-PL: "Jak długo mysz musi pozostać przy dolnej krawędzi (0-2000, domyślnie 0)"
    $description:th-TH: "เมาส์ต้องอยู่ที่ขอบล่างนานเท่าใด (0-2000 ค่าเริ่มต้น 0)"
    $description:zh-TW: "滑鼠需要在底部邊緣停留多久（0-2000，預設 0）"
  - revealHeight: 0
    $name: Height over the bottom edge that brings it up (px at 100% scale)
    $name:pt-BR: Altura acima da borda de baixo que faz ela aparecer (px na escala de 100%)
    $name:zh-CN: 底部边缘上方触发显示的高度（像素，按 100% 缩放）
    $name:de-DE: Höhe über dem unteren Rand, die sie einblendet (px bei 100 % Skalierung)
    $name:es: Altura sobre el borde inferior que la muestra (px con escala al 100 %)
    $name:ru-RU: Высота над нижним краем, при которой она появляется (пикс. при масштабе 100%)
    $name:ja-JP: 表示のきっかけになる下端からの高さ (px、100% スケール時)
    $name:vi-VN: "Chiều cao vùng kích hoạt ở mép dưới (px, tỷ lệ 100%)"
    $name:fr-FR: "Hauteur au-dessus du bord inférieur qui la fait remonter (px à l'échelle 100 %)"
    $name:tr-TR: "Alt kenarın üstünde onu getiren yükseklik (%100 ölçekte px)"
    $name:ko-KR: "표시되는 아래쪽 가장자리 위의 높이 (100% 배율일 때 px)"
    $name:id-ID: "Tinggi di atas tepi bawah yang memunculkannya (px pada skala 100%)"
    $name:pl-PL: "Wysokość nad dolną krawędzią, która go wysuwa (px przy skali 100%)"
    $name:th-TH: "ความสูงเหนือขอบล่างที่เรียกขึ้นมา (px ที่สเกล 100%)"
    $name:zh-TW: "底部邊緣上方可叫出它的高度（像素，以 100% 縮放計）"
    $description: The same on every monitor. 0 is automatic (the default), only the edge itself, and the icons' height on a monitor with another one below it (where the mouse easily goes past the edge). Only for "Dock" and "Windows taskbar, transparent" (0-120, default 0)
    $description:pt-BR: A mesma em todos os monitores. 0 é automático (o padrão), só a própria borda, e a altura dos ícones num monitor com outro embaixo dele (onde o mouse passa fácil da borda). Só para "Dock" e "Barra do Windows transparente" (0-120, padrão 0)
    $description:zh-CN: 所有显示器相同。0 为自动（默认）：只有边缘本身；下方还有另一台显示器时为图标的高度（鼠标很容易越过边缘）。仅适用于"程序坞"和"Windows 任务栏，透明"（0-120，默认 0）
    $description:de-DE: "Gleich auf jedem Monitor. 0 ist automatisch, der Standard: nur der Rand selbst und die Symbolhöhe auf einem Monitor mit einem weiteren darunter (wo die Maus leicht über den Rand hinausgeht). Nur für \"Dock\" und \"Windows-Taskleiste, transparent\" (0-120, Standard 0)"
    $description:es: "Igual en todos los monitores. 0 es automático, el valor predeterminado: solo el borde en sí, y la altura de los iconos en un monitor con otro debajo (donde el ratón se pasa fácilmente del borde). Solo para \"Dock\" y \"Barra de tareas de Windows, transparente\" (0-120, predeterminado 0)"
    $description:ru-RU: "Одинаково на всех мониторах. 0 — автоматически, по умолчанию: только сам край, а на мониторе с другим монитором снизу (где мышь легко проскакивает край) — высота значков. Только для «Док» и «Панель задач Windows, прозрачная» (0-120, по умолчанию 0)"
    $description:ja-JP: "すべてのモニターで共通です。0 は自動（既定）: 端そのもののみ。下に別のモニターがある場合（マウスが端を通り過ぎやすい）はアイコンの高さになります。「Dock」と「Windows タスクバー、透明」のみ（0-120、既定値 0）"
    $description:vi-VN: "Áp dụng cùng một giá trị cho mọi màn hình. Đặt 0 để tự động: chỉ nhận chuột ở sát mép dưới; nếu có màn hình khác nằm bên dưới, vùng kích hoạt cao bằng biểu tượng để dễ thao tác khi chuột đi qua ranh giới hai màn hình. Chỉ áp dụng cho Dock và thanh tác vụ trong suốt (0–120, mặc định 0)"
    $description:fr-FR: "Identique sur chaque écran. 0 est automatique (par défaut) : seulement le bord lui-même, et la hauteur des icônes sur un écran qui en a un autre en dessous (où la souris dépasse facilement le bord). Uniquement pour \"Dock\" et \"Barre des tâches Windows, transparente\" (0-120, par défaut 0)"
    $description:tr-TR: "Her monitörde aynıdır. 0 otomatiktir (varsayılan): yalnızca kenarın kendisi ve altında başka bir monitör olan monitörde simgelerin yüksekliği (orada fare kenarı kolayca geçer). Yalnızca \"Dock\" ve \"Windows görev çubuğu, saydam\" için (0-120, varsayılan 0)"
    $description:ko-KR: "모든 모니터에 동일하게 적용돼요. 0은 자동(기본값)이며 가장자리 자체만 반응하고, 아래에 다른 모니터가 있는 모니터(마우스가 가장자리를 쉽게 지나치는 곳)에서는 아이콘 높이만큼 반응해요. \"Dock\"과 \"Windows 작업 표시줄, 투명\"에만 적용돼요 (0–120, 기본값 0)"
    $description:id-ID: "Sama di setiap monitor. 0 berarti otomatis (default): hanya tepinya saja, dan setinggi ikon pada monitor yang memiliki monitor lain di bawahnya (tempat mouse mudah melewati tepi). Hanya untuk \"Dok\" dan \"Bilah tugas Windows, transparan\" (0-120, default 0)"
    $description:pl-PL: "Tak samo na każdym monitorze. 0 to automatycznie (domyślnie): tylko sama krawędź, a wysokość ikon na monitorze, pod którym jest inny (gdzie mysz łatwo przejeżdża przez krawędź). Tylko dla „Dock” i „Pasek zadań Windows, przezroczysty” (0-120, domyślnie 0)"
    $description:th-TH: "เหมือนกันทุกหน้าจอ 0 คืออัตโนมัติ (ค่าเริ่มต้น): เฉพาะขอบเท่านั้น และเท่าความสูงไอคอนบนหน้าจอที่มีอีกจออยู่ด้านล่าง (ซึ่งเมาส์เลยขอบได้ง่าย) เฉพาะ \"Dock\" และ \"ทาสก์บาร์ Windows แบบโปร่งใส\" (0-120 ค่าเริ่มต้น 0)"
    $description:zh-TW: "所有螢幕相同。0 為自動（預設）：只有邊緣本身；下方還有另一台螢幕時為圖示的高度（滑鼠很容易越過邊緣）。僅適用於「Dock」和「Windows 工作列，透明」（0-120，預設 0）"
  - hideDelay: 400
    $name: Wait before hiding (ms)
    $name:pt-BR: Espera para esconder (ms)
    $name:zh-CN: 隐藏前等待（毫秒）
    $name:de-DE: Wartezeit vor dem Ausblenden (ms)
    $name:es: Espera antes de ocultar (ms)
    $name:ru-RU: Задержка перед скрытием (мс)
    $name:ja-JP: 非表示までの待ち時間 (ms)
    $name:vi-VN: "Độ trễ trước khi ẩn (ms)"
    $name:fr-FR: "Délai avant le masquage (ms)"
    $name:tr-TR: "Gizlemeden önce bekle (ms)"
    $name:ko-KR: "숨기기 전 대기 시간 (ms)"
    $name:id-ID: "Tunggu sebelum menyembunyikan (ms)"
    $name:pl-PL: "Opóźnienie ukrycia (ms)"
    $name:th-TH: "รอก่อนซ่อน (มิลลิวินาที)"
    $name:zh-TW: "隱藏前等待（毫秒）"
    $description: How long it stays after the mouse leaves it (0-5000, default 400)
    $description:pt-BR: Quanto tempo ela fica depois que o mouse sai (0-5000, padrão 400)
    $description:zh-CN: 鼠标离开后它保留多久（0-5000，默认 400）
    $description:de-DE: Wie lange sie bleibt, nachdem die Maus sie verlassen hat (0-5000, Standard 400)
    $description:es: Cuánto tiempo se queda tras salir el ratón (0-5000, predeterminado 400)
    $description:ru-RU: Как долго она остаётся после ухода мыши (0-5000, по умолчанию 400)
    $description:ja-JP: マウスが離れてから表示を続ける時間（0-5000、既定値 400）
    $description:vi-VN: "Thời gian chờ từ khi đưa chuột ra khỏi thanh tác vụ đến khi thanh tự ẩn (0–5000, mặc định 400)"
    $description:fr-FR: "Durée pendant laquelle elle reste après le départ de la souris (0-5000, par défaut 400)"
    $description:tr-TR: "Fare ondan ayrıldıktan sonra ne kadar açık kalacağı (0-5000, varsayılan 400)"
    $description:ko-KR: "마우스가 벗어난 뒤 머무는 시간이에요 (0–5000, 기본값 400)"
    $description:id-ID: "Berapa lama bilah tetap tampil setelah mouse meninggalkannya (0-5000, default 400)"
    $description:pl-PL: "Jak długo zostaje po opuszczeniu go przez mysz (0-5000, domyślnie 400)"
    $description:th-TH: "ค้างอยู่นานเท่าใดหลังเมาส์ออก (0-5000 ค่าเริ่มต้น 400)"
    $description:zh-TW: "滑鼠離開後它保留多久（0-5000，預設 400）"
  - showDuration: 260
    $name: Showing animation (ms)
    $name:pt-BR: Animação de aparecer (ms)
    $name:zh-CN: 显示动画（毫秒）
    $name:de-DE: Einblendanimation (ms)
    $name:es: Animación de aparición (ms)
    $name:ru-RU: Анимация появления (мс)
    $name:ja-JP: 表示アニメーション (ms)
    $name:vi-VN: "Thời lượng hiệu ứng hiện (ms)"
    $name:fr-FR: "Animation d'affichage (ms)"
    $name:tr-TR: "Gösterme animasyonu (ms)"
    $name:ko-KR: "표시 애니메이션 (ms)"
    $name:id-ID: "Animasi muncul (ms)"
    $name:pl-PL: "Animacja pokazania (ms)"
    $name:th-TH: "แอนิเมชันตอนแสดง (มิลลิวินาที)"
    $name:zh-TW: "顯示動畫（毫秒）"
    $description: How long it takes to slide in, with a little spring; 0 is instant, and the speed in the animations group changes it too (0-1000, default 260)
    $description:pt-BR: Quanto tempo ela leva para entrar, com um leve efeito de mola; 0 é na hora, e a velocidade do grupo de animações também muda isso (0-1000, padrão 260)
    $description:zh-CN: 滑入所需的时间，带一点弹性；0 为立即，动画分组中的速度也会影响它（0-1000，默认 260）
    $description:de-DE: Wie lange das Hineingleiten mit leichter Federung dauert; 0 ist sofort, und die Geschwindigkeit in der Animationsgruppe ändert es ebenfalls (0-1000, Standard 260)
    $description:es: Cuánto tarda en deslizarse hacia dentro, con un pequeño rebote; 0 es instantáneo, y la velocidad del grupo de animaciones también lo cambia (0-1000, predeterminado 260)
    $description:ru-RU: Сколько длится выезд с лёгким пружинным эффектом; 0 — мгновенно, скорость в группе анимаций тоже влияет (0-1000, по умолчанию 260)
    $description:ja-JP: わずかなバネ効果でスライドインする時間。0 は即時で、アニメーション グループの速度にも影響されます（0-1000、既定値 260）
    $description:vi-VN: "Thời gian thanh tác vụ trượt lên, kèm độ nảy nhẹ. Đặt 0 để hiện ngay. Giá trị này còn chịu ảnh hưởng của Tốc độ hiệu ứng trong nhóm Hiệu ứng chuyển động (0–1000, mặc định 260)"
    $description:fr-FR: "Durée de l'entrée en glissant, avec un petit effet de ressort ; 0 est instantané, et la vitesse du groupe des animations la modifie aussi (0-1000, par défaut 260)"
    $description:tr-TR: "Hafif bir yay etkisiyle içeri kayması ne kadar sürer; 0 anında demektir ve animasyonlar grubundaki hız da bunu değiştirir (0-1000, varsayılan 260)"
    $description:ko-KR: "약간의 탄성과 함께 나타나는 데 걸리는 시간이에요. 0은 즉시이며 애니메이션 그룹의 속도도 영향을 줘요 (0–1000, 기본값 260)"
    $description:id-ID: "Berapa lama waktu untuk meluncur masuk, dengan sedikit pegas; 0 berarti instan, dan kecepatan di grup animasi juga mengubahnya (0-1000, default 260)"
    $description:pl-PL: "Ile trwa wysuwanie, z lekkim sprężynowaniem; 0 to natychmiast, a szybkość z grupy animacji też to zmienia (0-1000, domyślnie 260)"
    $description:th-TH: "ใช้เวลาเลื่อนเข้านานเท่าใด พร้อมการเด้งเล็กน้อย 0 คือทันที และความเร็วในกลุ่มแอนิเมชันก็มีผลด้วย (0-1000 ค่าเริ่มต้น 260)"
    $description:zh-TW: "滑入所需的時間，帶一點彈性；0 為立即，動畫群組中的速度也會影響它（0-1000，預設 260）"
  - hideDuration: 220
    $name: Hiding animation (ms)
    $name:pt-BR: Animação de esconder (ms)
    $name:zh-CN: 隐藏动画（毫秒）
    $name:de-DE: Ausblendanimation (ms)
    $name:es: Animación de ocultación (ms)
    $name:ru-RU: Анимация скрытия (мс)
    $name:ja-JP: 非表示アニメーション (ms)
    $name:vi-VN: "Thời lượng hiệu ứng ẩn (ms)"
    $name:fr-FR: "Animation de masquage (ms)"
    $name:tr-TR: "Gizleme animasyonu (ms)"
    $name:ko-KR: "숨김 애니메이션 (ms)"
    $name:id-ID: "Animasi sembunyi (ms)"
    $name:pl-PL: "Animacja ukrycia (ms)"
    $name:th-TH: "แอนิเมชันตอนซ่อน (มิลลิวินาที)"
    $name:zh-TW: "隱藏動畫（毫秒）"
    $description: How long it takes to slide out; 0 is instant (0-1000, default 220)
    $description:pt-BR: Quanto tempo ela leva para sair; 0 é na hora (0-1000, padrão 220)
    $description:zh-CN: 滑出所需的时间；0 为立即（0-1000，默认 220）
    $description:de-DE: Wie lange das Hinausgleiten dauert; 0 ist sofort (0-1000, Standard 220)
    $description:es: Cuánto tarda en deslizarse hacia fuera; 0 es instantáneo (0-1000, predeterminado 220)
    $description:ru-RU: Сколько длится уход; 0 — мгновенно (0-1000, по умолчанию 220)
    $description:ja-JP: スライドアウトする時間。0 は即時（0-1000、既定値 220）
    $description:vi-VN: "Thời gian thanh tác vụ trượt xuống khi ẩn. Đặt 0 để ẩn ngay (0–1000, mặc định 220)"
    $description:fr-FR: "Durée de la sortie en glissant ; 0 est instantané (0-1000, par défaut 220)"
    $description:tr-TR: "Dışarı kayması ne kadar sürer; 0 anında demektir (0-1000, varsayılan 220)"
    $description:ko-KR: "사라지는 데 걸리는 시간이에요. 0은 즉시예요 (0–1000, 기본값 220)"
    $description:id-ID: "Berapa lama waktu untuk meluncur keluar; 0 berarti instan (0-1000, default 220)"
    $description:pl-PL: "Ile trwa chowanie; 0 to natychmiast (0-1000, domyślnie 220)"
    $description:th-TH: "ใช้เวลาเลื่อนออกนานเท่าใด 0 คือทันที (0-1000 ค่าเริ่มต้น 220)"
    $description:zh-TW: "滑出所需的時間；0 為立即（0-1000，預設 220）"
  - fullscreenGuard: true
    $name: Not over games and videos in full screen
    $name:pt-BR: Não aparecer sobre jogos e vídeos em tela cheia
    $name:zh-CN: 不在全屏游戏和视频上方出现
    $name:de-DE: Nicht über Spielen und Videos im Vollbild
    $name:es: No sobre juegos ni vídeos en pantalla completa
    $name:ru-RU: Не поверх игр и видео на весь экран
    $name:ja-JP: 全画面のゲームや動画の上には表示しない
    $name:vi-VN: "Không hiện đè lên trò chơi hoặc video toàn màn hình"
    $name:fr-FR: "Pas sur les jeux et vidéos en plein écran"
    $name:tr-TR: "Tam ekran oyun ve videoların üzerinde değil"
    $name:ko-KR: "전체 화면 게임과 동영상 위에서는 표시 안 함"
    $name:id-ID: "Tidak di atas game dan video layar penuh"
    $name:pl-PL: "Nie nad grami i filmami na pełnym ekranie"
    $name:th-TH: "ไม่แสดงทับเกมและวิดีโอแบบเต็มจอ"
    $name:zh-TW: "不在全螢幕遊戲和影片上方出現"
    $description: The mouse at the bottom edge doesn't bring it up over them (the Windows key still does)
    $description:pt-BR: O mouse na borda de baixo não faz ela aparecer sobre eles (a tecla Windows continua funcionando)
    $description:zh-CN: 鼠标移到底部边缘不会让它出现在它们上方（Windows 键仍然可以）
    $description:de-DE: Die Maus am unteren Rand blendet sie darüber nicht ein (die Windows-Taste schon)
    $description:es: El ratón en el borde inferior no la muestra sobre ellos (la tecla Windows sí)
    $description:ru-RU: Мышь у нижнего края не вызывает её поверх них (клавиша Windows по-прежнему вызывает)
    $description:ja-JP: 下端にマウスを置いても、それらの上には表示されません（Windows キーでは引き続き表示されます）
    $description:vi-VN: "Đưa chuột xuống mép dưới sẽ không làm thanh tác vụ hiện đè lên nội dung toàn màn hình. Nhấn phím Windows vẫn có thể hiện thanh tác vụ"
    $description:fr-FR: "La souris sur le bord inférieur ne la fait pas remonter par-dessus (la touche Windows le fait toujours)"
    $description:tr-TR: "Fare alt kenarda olsa da bunların üzerinde açılmaz (Windows tuşu yine açar)"
    $description:ko-KR: "그 위에서는 마우스를 아래쪽 가장자리에 대도 나타나지 않아요(Windows 키는 그대로 동작해요)"
    $description:id-ID: "Mouse di tepi bawah tidak memunculkannya di atas game dan video (tombol Windows tetap bisa)"
    $description:pl-PL: "Mysz przy dolnej krawędzi nie wysuwa go nad nimi (klawisz Windows nadal tak)"
    $description:th-TH: "เมาส์ที่ขอบล่างจะไม่เรียกขึ้นมาทับสิ่งเหล่านั้น (ปุ่ม Windows ยังใช้ได้)"
    $description:zh-TW: "滑鼠移到底部邊緣不會讓它出現在它們上方（Windows 鍵仍然可以）"
  $name: Hiding and showing
  $name:pt-BR: Esconder e mostrar
  $name:zh-CN: 隐藏和显示
  $name:de-DE: Aus- und Einblenden
  $name:es: Ocultar y mostrar
  $name:ru-RU: Скрытие и показ
  $name:ja-JP: 非表示と表示
  $name:vi-VN: "Tự động ẩn và hiện"
  $name:fr-FR: "Masquage et affichage"
  $name:tr-TR: "Gizleme ve gösterme"
  $name:ko-KR: "숨기기와 표시"
  $name:id-ID: "Menyembunyikan dan menampilkan"
  $name:pl-PL: "Ukrywanie i pokazywanie"
  $name:th-TH: "การซ่อนและแสดง"
  $name:zh-TW: "隱藏和顯示"
  $description: Hiding the taskbar is for every choice above; the waits, the animations and full screen only for "Dock" and "Windows taskbar, transparent" (the others hide the Windows way)
  $description:pt-BR: Esconder a barra vale para todas as opções acima; as esperas, as animações e a tela cheia só para "Dock" e "Barra do Windows transparente" (as outras se escondem do jeito do Windows)
  $description:zh-CN: 隐藏任务栏适用于上面的所有选项；等待、动画和全屏仅适用于"程序坞"和"Windows 任务栏，透明"（其他选项按 Windows 自己的方式隐藏）
  $description:de-DE: Das Ausblenden der Taskleiste gilt für jede Auswahl oben; Wartezeiten, Animationen und Vollbild nur für "Dock" und "Windows-Taskleiste, transparent" (die anderen blenden sich nach Windows-Art aus)
  $description:es: Ocultar la barra de tareas vale para todas las opciones de arriba; las esperas, las animaciones y la pantalla completa solo para "Dock" y "Barra de tareas de Windows, transparente" (las demás se ocultan a la manera de Windows)
  $description:ru-RU: Скрытие панели задач действует для всех вариантов выше; задержки, анимации и полный экран — только для «Док» и «Панель задач Windows, прозрачная» (остальные скрываются средствами Windows)
  $description:ja-JP: タスクバーの非表示は上のすべての選択肢に適用されます。待ち時間、アニメーション、全画面は「Dock」と「Windows タスクバー、透明」のみ（他は Windows の方法で隠れます）
  $description:vi-VN: "Chế độ tự động ẩn áp dụng cho mọi kiểu thanh tác vụ. Độ trễ, hiệu ứng và tùy chọn không hiện đè lên nội dung toàn màn hình chỉ áp dụng cho Dock và thanh tác vụ trong suốt; các kiểu còn lại dùng cơ chế ẩn mặc định của Windows"
  $description:fr-FR: "Le masquage de la barre des tâches vaut pour tous les choix ci-dessus ; les délais, les animations et le plein écran seulement pour \"Dock\" et \"Barre des tâches Windows, transparente\" (les autres se masquent à la manière de Windows)"
  $description:tr-TR: "Görev çubuğunu gizleme yukarıdaki tüm seçenekler için geçerlidir; beklemeler, animasyonlar ve tam ekran yalnızca \"Dock\" ve \"Windows görev çubuğu, saydam\" içindir (diğerleri Windows'un kendi yöntemiyle gizler)"
  $description:ko-KR: "작업 표시줄 숨기기는 위의 모든 선택에 적용되고, 대기 시간, 애니메이션, 전체 화면은 \"Dock\"과 \"Windows 작업 표시줄, 투명\"에만 적용돼요(나머지는 Windows 방식으로 숨겨요)"
  $description:id-ID: "Menyembunyikan bilah tugas berlaku untuk setiap pilihan di atas; jeda tunggu, animasi, dan layar penuh hanya untuk \"Dok\" dan \"Bilah tugas Windows, transparan\" (yang lain disembunyikan dengan cara Windows)"
  $description:pl-PL: "Ukrywanie paska zadań działa przy każdej opcji powyżej; opóźnienia, animacje i pełny ekran tylko dla „Dock” i „Pasek zadań Windows, przezroczysty” (pozostałe chowają się na sposób Windows)"
  $description:th-TH: "การซ่อนทาสก์บาร์ใช้ได้กับทุกตัวเลือกด้านบน ส่วนการรอ แอนิเมชัน และเต็มจอ ใช้ได้เฉพาะ \"Dock\" และ \"ทาสก์บาร์ Windows แบบโปร่งใส\" (แบบอื่นซ่อนตามวิธีของ Windows)"
  $description:zh-TW: "隱藏工作列適用於上方所有選項；等待、動畫和全螢幕僅適用於「Dock」和「Windows 工作列，透明」（其他選項以 Windows 自己的方式隱藏）"
- icons:
  - magnification: 170
    $name: Icon magnification (%)
    $name:pt-BR: Ampliação dos ícones (%)
    $name:zh-CN: 图标放大（%）
    $name:de-DE: Symbolvergrößerung (%)
    $name:es: Ampliación de iconos (%)
    $name:ru-RU: Увеличение значков (%)
    $name:ja-JP: アイコンの拡大 (%)
    $name:vi-VN: "Mức phóng đại biểu tượng (%)"
    $name:fr-FR: "Agrandissement des icônes (%)"
    $name:tr-TR: "Simge büyütme (%)"
    $name:ko-KR: "아이콘 확대 (%)"
    $name:id-ID: "Pembesaran ikon (%)"
    $name:pl-PL: "Powiększenie ikon (%)"
    $name:th-TH: "การขยายไอคอน (%)"
    $name:zh-TW: "圖示放大（%）"
    $description: How big the icon under the mouse gets, in a wave like on macOS, pushing its neighbors aside; 100 turns it off. The dock makes room above itself for them; on the transparent taskbar they only grow up to its top (100-200, default 170)
    $description:pt-BR: O quanto o ícone embaixo do mouse cresce, numa onda como no macOS, afastando os vizinhos; 100 desliga. A dock abre espaço acima dela para eles; na barra transparente eles só crescem até o topo dela (100-200, padrão 170)
    $description:zh-CN: 鼠标下的图标放大多少，像 macOS 一样呈波浪状，并把相邻图标推开；100 为关闭。程序坞会在上方留出空间；在透明任务栏上图标最多只能放大到任务栏顶部（100-200，默认 170）
    $description:de-DE: Wie groß das Symbol unter der Maus wird, in einer Welle wie unter macOS, wobei die Nachbarn zur Seite rücken; 100 schaltet es aus. Das Dock schafft darüber Platz dafür; in der transparenten Taskleiste wachsen sie nur bis zu ihrer Oberkante (100-200, Standard 170)
    $description:es: Cuánto crece el icono bajo el ratón, en una onda como en macOS, apartando a sus vecinos; 100 lo desactiva. El dock deja espacio encima para ellos; en la barra de tareas transparente solo crecen hasta su borde superior (100-200, predeterminado 170)
    $description:ru-RU: Насколько увеличивается значок под мышью волной, как в macOS, раздвигая соседние; 100 — выключено. Док освобождает над собой место для них; на прозрачной панели задач они вырастают только до её верха (100-200, по умолчанию 170)
    $description:ja-JP: マウスの下のアイコンが macOS のように波状に拡大し、隣のアイコンを押し広げる大きさ。100 でオフ。Dock は上に余白を作ります。透明タスクバーでは、上端までしか拡大しません（100-200、既定値 170）
    $description:vi-VN: "Phóng to biểu tượng dưới con trỏ theo hiệu ứng sóng của macOS, đồng thời đẩy các biểu tượng lân cận sang hai bên. Đặt 100 để tắt. Với Dock, biểu tượng có thể mở rộng lên phía trên; với thanh tác vụ trong suốt, biểu tượng chỉ phóng to đến mép trên của thanh (100–200, mặc định 170)"
    $description:fr-FR: "Taille de l'icône sous la souris, en vague comme sur macOS, en repoussant ses voisines ; 100 le désactive. Le dock fait de la place au-dessus de lui pour elles ; sur la barre des tâches transparente, elles ne grandissent que jusqu'à son sommet (100-200, par défaut 170)"
    $description:tr-TR: "Farenin altındaki simge macOS'taki gibi dalga biçiminde ne kadar büyür, komşularını kenara iter; 100 bunu kapatır. Dock bunlar için üstünde yer açar; saydam görev çubuğunda yalnızca üst kenarına kadar büyürler (100-200, varsayılan 170)"
    $description:ko-KR: "마우스 아래의 아이콘이 macOS처럼 물결 모양으로 커지며 이웃 아이콘을 밀어내요. 100이면 꺼져요. Dock은 확대된 아이콘을 위해 위쪽에 공간을 확보하고, 투명 작업 표시줄에서는 위쪽 끝까지만 커져요 (100–200, 기본값 170)"
    $description:id-ID: "Seberapa besar ikon di bawah mouse membesar, dalam gelombang seperti di macOS, mendorong ikon di sebelahnya; 100 menonaktifkannya. Dok menyediakan ruang di atasnya untuk itu; pada bilah tugas transparan, ikon hanya membesar sampai batas atasnya (100-200, default 170)"
    $description:pl-PL: "Jak bardzo rośnie ikona pod myszą, falą jak w macOS, odsuwając sąsiednie; 100 to wyłącza. Dock robi na nie miejsce nad sobą; na przezroczystym pasku zadań rosną tylko do jego górnej krawędzi (100-200, domyślnie 170)"
    $description:th-TH: "ไอคอนใต้เมาส์ขยายใหญ่แค่ไหน เป็นคลื่นแบบ macOS และดันไอคอนข้างๆ ออกไป 100 คือปิด Dock จะเว้นที่ด้านบนไว้ให้ ส่วนบนทาสก์บาร์แบบโปร่งใส ไอคอนขยายได้แค่ถึงขอบบนของทาสก์บาร์ (100-200 ค่าเริ่มต้น 170)"
    $description:zh-TW: "滑鼠下方的圖示放大多少，像 macOS 一樣呈波浪狀，並把相鄰圖示推開；100 為關閉。Dock 會在上方留出空間；在透明工作列上，圖示最多只能放大到工作列頂端（100-200，預設 170）"
  - magnificationRange: 150
    $name: Magnification reach (px)
    $name:pt-BR: Alcance da ampliação (px)
    $name:zh-CN: 放大范围（像素）
    $name:de-DE: Reichweite der Vergrößerung (px)
    $name:es: Alcance de la ampliación (px)
    $name:ru-RU: Зона увеличения (px)
    $name:ja-JP: 拡大の範囲 (px)
    $name:vi-VN: "Phạm vi phóng đại (px)"
    $name:fr-FR: "Portée de l'agrandissement (px)"
    $name:tr-TR: "Büyütme erişimi (px)"
    $name:ko-KR: "확대 범위 (px)"
    $name:id-ID: "Jangkauan pembesaran (px)"
    $name:pl-PL: "Zasięg powiększenia (px)"
    $name:th-TH: "ระยะการขยาย (px)"
    $name:zh-TW: "放大範圍（像素）"
    $description: How far from the mouse the neighboring icons still grow. Only with magnification above 100 (40-300, default 150)
    $description:pt-BR: Até que distância do mouse os ícones vizinhos também crescem. Só com ampliação acima de 100 (40-300, padrão 150)
    $description:zh-CN: 距离鼠标多远的相邻图标也会放大。仅在放大大于 100 时有效（40-300，默认 150）
    $description:de-DE: Wie weit von der Maus entfernt die Nachbarsymbole noch wachsen. Nur bei Vergrößerung über 100 (40-300, Standard 150)
    $description:es: A qué distancia del ratón siguen creciendo los iconos vecinos. Solo con ampliación superior a 100 (40-300, predeterminado 150)
    $description:ru-RU: На каком расстоянии от мыши соседние значки ещё увеличиваются. Только при увеличении больше 100 (40-300, по умолчанию 150)
    $description:ja-JP: マウスからどこまで離れた隣のアイコンまで拡大するか。拡大が 100 を超えるときのみ（40-300、既定値 150）
    $description:vi-VN: "Khoảng cách tính từ con trỏ mà các biểu tượng lân cận vẫn được phóng to. Chỉ có tác dụng khi mức phóng đại lớn hơn 100% (40–300, mặc định 150)"
    $description:fr-FR: "Distance à partir de la souris jusqu'où les icônes voisines grandissent encore. Uniquement avec un agrandissement supérieur à 100 (40-300, par défaut 150)"
    $description:tr-TR: "Komşu simgelerin fareden ne kadar uzağa kadar hâlâ büyüdüğü. Yalnızca büyütme 100'ün üzerindeyken (40-300, varsayılan 150)"
    $description:ko-KR: "마우스에서 얼마나 떨어진 이웃 아이콘까지 커지는지예요. 확대가 100보다 클 때만 적용돼요 (40–300, 기본값 150)"
    $description:id-ID: "Seberapa jauh dari mouse ikon di sekitarnya masih membesar. Hanya dengan pembesaran di atas 100 (40-300, default 150)"
    $description:pl-PL: "Jak daleko od myszy sąsiednie ikony jeszcze rosną. Tylko przy powiększeniu powyżej 100 (40-300, domyślnie 150)"
    $description:th-TH: "ไอคอนข้างเคียงที่ห่างจากเมาส์แค่ไหนยังขยายอยู่ เฉพาะเมื่อการขยายมากกว่า 100 (40-300 ค่าเริ่มต้น 150)"
    $description:zh-TW: "距離滑鼠多遠的相鄰圖示也會放大。僅在放大大於 100 時有效（40-300，預設 150）"
  - onlyApps: false
    $name: Also on "Windows taskbar, only the apps"
    $name:pt-BR: Também na "Barra do Windows só com os apps"
    $name:zh-CN: 也用于"Windows 任务栏，只显示应用"
    $name:de-DE: Auch für "Windows-Taskleiste, nur die Apps"
    $name:es: También en "Barra de tareas de Windows, solo las apps"
    $name:ru-RU: Также для «Панель задач Windows, только приложения»
    $name:ja-JP: 「Windows タスクバー、アプリのみ」でも使う
    $name:vi-VN: "Áp dụng cả cho thanh tác vụ chỉ hiện ứng dụng"
    $name:fr-FR: "Aussi sur \"Barre des tâches Windows, seulement les apps\""
    $name:tr-TR: "\"Windows görev çubuğu, yalnızca uygulamalar\" için de"
    $name:ko-KR: "\"Windows 작업 표시줄, 앱만 표시\"에도 적용"
    $name:id-ID: "Juga pada \"Bilah tugas Windows, hanya aplikasi\""
    $name:pl-PL: "Także na „Pasek zadań Windows, tylko aplikacje”"
    $name:th-TH: "ใช้กับ \"ทาสก์บาร์ Windows แสดงเฉพาะแอป\" ด้วย"
    $name:zh-TW: "也用於「Windows 工作列，只顯示應用程式」"
    $description: The magnification and the bounces on that taskbar too (the icons grow up to its top), and "When it hides" with Windows' own auto-hide. Off, that taskbar stays as Windows has it
    $description:pt-BR: A ampliação e os pulos nessa barra também (os ícones crescem até o topo dela), e o "Quando esconder" com o esconder automático do próprio Windows. Desligado, essa barra fica como o Windows a deixa
    $description:zh-CN: 该任务栏也使用放大和跳动（图标最多放大到任务栏顶部），并在 Windows 自带的自动隐藏下使用"何时隐藏"。关闭时，该任务栏保持 Windows 的原样
    $description:de-DE: Die Vergrößerung und das Hüpfen auch in dieser Taskleiste (die Symbole wachsen bis zu ihrer Oberkante) und "Wann sie sich ausblendet" mit dem automatischen Ausblenden von Windows. Aus, bleibt diese Taskleiste, wie Windows sie hat
    $description:es: La ampliación y los rebotes también en esa barra (los iconos crecen hasta su borde superior), y "Cuándo se oculta" con la ocultación automática del propio Windows. Desactivado, esa barra queda como la tiene Windows
    $description:ru-RU: Увеличение и подпрыгивание и на этой панели (значки вырастают до её верха), а также «Когда скрывать» с автоскрытием самой Windows. Если выключено, эта панель остаётся такой, как в Windows
    $description:ja-JP: そのタスクバーでも拡大とバウンスを使い（アイコンは上端まで拡大）、Windows 自身の自動非表示で「隠すタイミング」を使います。オフのときは Windows のままです
    $description:vi-VN: "Dùng hiệu ứng phóng đại và nảy trên thanh tác vụ Windows ở chế độ chỉ hiện ứng dụng; biểu tượng chỉ phóng to đến mép trên của thanh. Đồng thời áp dụng Điều kiện tự động ẩn cùng chế độ tự động ẩn của Windows. Khi tắt, thanh tác vụ giữ cách hoạt động mặc định của Windows"
    $description:fr-FR: "L'agrandissement et les rebonds sur cette barre des tâches aussi (les icônes grandissent jusqu'à son sommet), et \"Quand elle se masque\" avec le masquage automatique de Windows. Désactivé, cette barre des tâches reste comme Windows la fait"
    $description:tr-TR: "O görev çubuğunda da büyütme ve zıplamalar (simgeler üst kenarına kadar büyür) ve Windows'un kendi otomatik gizlemesiyle \"Ne zaman gizlenir\". Kapalıyken o görev çubuğu Windows'taki gibi kalır"
    $description:ko-KR: "그 작업 표시줄에도 확대와 튀어 오르기를 적용하고(아이콘이 위쪽 끝까지 커져요), \"숨기는 시점\"을 Windows 자체 자동 숨기기에도 적용해요. 끄면 그 작업 표시줄은 Windows 기본 상태로 남아요"
    $description:id-ID: "Pembesaran dan pantulan juga pada bilah tugas itu (ikon membesar sampai batas atasnya), dan \"Kapan disembunyikan\" dengan sembunyi otomatis bawaan Windows. Jika nonaktif, bilah tugas itu tetap seperti bawaan Windows"
    $description:pl-PL: "Powiększenie i podskoki również na tym pasku (ikony rosną do jego górnej krawędzi) oraz „Kiedy się chowa” z autoukrywaniem Windows. Wyłączone: ten pasek zostaje taki, jak ma go Windows"
    $description:th-TH: "การขยายและการเด้งบนทาสก์บาร์นั้นด้วย (ไอคอนขยายได้ถึงขอบบน) และ \"ซ่อนเมื่อใด\" ด้วยการซ่อนอัตโนมัติของ Windows เอง หากปิด ทาสก์บาร์นั้นจะเป็นแบบที่ Windows ตั้งไว้"
    $description:zh-TW: "該工作列也使用放大和跳動（圖示最多放大到工作列頂端），並在 Windows 內建的自動隱藏下使用「何時隱藏」。關閉時，該工作列維持 Windows 原本的樣子"
  - bounceOnLaunch: true
    $name: Bounce while an app opens
    $name:pt-BR: Pular enquanto um app abre
    $name:zh-CN: 应用打开时跳动
    $name:de-DE: Hüpfen, während eine App startet
    $name:es: Rebotar mientras se abre una app
    $name:ru-RU: Подпрыгивание при открытии приложения
    $name:ja-JP: アプリの起動中にバウンス
    $name:vi-VN: "Nảy biểu tượng khi mở ứng dụng"
    $name:fr-FR: "Rebondir pendant l'ouverture d'une app"
    $name:tr-TR: "Uygulama açılırken zıpla"
    $name:ko-KR: "앱이 열릴 때 튀어 오르기"
    $name:id-ID: "Memantul saat aplikasi dibuka"
    $name:pl-PL: "Podskakiwanie przy otwieraniu aplikacji"
    $name:th-TH: "เด้งขณะแอปกำลังเปิด"
    $name:zh-TW: "應用程式開啟時跳動"
    $description: The icon of an app being opened bounces until its window shows, like on macOS (not with the "partial" or no animations)
    $description:pt-BR: O ícone de um app abrindo pula até a janela dele aparecer, como no macOS (não com animações "parciais" ou sem animações)
    $description:zh-CN: 正在打开的应用图标会一直跳动，直到窗口出现，像 macOS 一样（"部分"动画或无动画时不会）
    $description:de-DE: Das Symbol einer startenden App hüpft, bis ihr Fenster erscheint, wie unter macOS (nicht bei "Teilweise" oder ohne Animationen)
    $description:es: El icono de una app que se abre rebota hasta que aparece su ventana, como en macOS (no con "Parcial" ni sin animaciones)
    $description:ru-RU: Значок открываемого приложения подпрыгивает, пока не появится его окно, как в macOS (не при «Частично» и без анимаций)
    $description:ja-JP: 起動中のアプリのアイコンは、macOS のようにウィンドウが表示されるまでバウンスします（「一部」またはアニメーションなしのときは無効）
    $description:vi-VN: "Biểu tượng nảy cho đến khi cửa sổ ứng dụng xuất hiện, tương tự macOS. Không áp dụng khi chọn hiệu ứng Cơ bản hoặc tắt hiệu ứng"
    $description:fr-FR: "L'icône d'une app en cours d'ouverture rebondit jusqu'à l'affichage de sa fenêtre, comme sur macOS (pas avec les animations \"Partiel\" ou \"Aucun\")"
    $description:tr-TR: "Açılmakta olan bir uygulamanın simgesi, penceresi görünene kadar macOS'taki gibi zıplar (\"kısmi\" ya da hiç animasyon olmadığında değil)"
    $description:ko-KR: "열리는 중인 앱의 아이콘이 창이 나타날 때까지 macOS처럼 튀어 올라요(\"일부\" 또는 \"없음\" 애니메이션에서는 제외)"
    $description:id-ID: "Ikon aplikasi yang sedang dibuka memantul hingga jendelanya tampil, seperti di macOS (tidak dengan animasi \"sebagian\" atau tanpa animasi)"
    $description:pl-PL: "Ikona otwieranej aplikacji podskakuje, aż pojawi się jej okno, jak w macOS (nie przy animacjach „częściowych” ani bez animacji)"
    $description:th-TH: "ไอคอนของแอปที่กำลังเปิดจะเด้งจนกว่าหน้าต่างจะปรากฏ แบบ macOS (ไม่ทำงานกับแอนิเมชัน \"บางส่วน\" หรือเมื่อปิดแอนิเมชัน)"
    $description:zh-TW: "正在開啟的應用程式圖示會一直跳動，直到視窗出現，像 macOS 一樣（「部分」動畫或無動畫時不會）"
  - keepOpenOnLaunch: true
    $name: Stay up while a clicked app opens
    $name:pt-BR: Ficar aberta enquanto um app clicado abre
    $name:zh-CN: 点击的应用打开时保持显示
    $name:de-DE: Oben bleiben, während eine angeklickte App startet
    $name:es: Quedarse arriba mientras se abre una app pulsada
    $name:ru-RU: Оставаться, пока открывается нажатое приложение
    $name:ja-JP: クリックしたアプリの起動中は表示したままにする
    $name:vi-VN: "Giữ thanh tác vụ hiển thị trong lúc mở ứng dụng"
    $name:fr-FR: "Rester affichée pendant l'ouverture d'une app cliquée"
    $name:tr-TR: "Tıklanan uygulama açılırken yukarıda kal"
    $name:ko-KR: "클릭한 앱이 열리는 동안 표시 유지"
    $name:id-ID: "Tetap tampil saat aplikasi yang diklik dibuka"
    $name:pl-PL: "Zostań widoczny, gdy otwiera się kliknięta aplikacja"
    $name:th-TH: "แสดงค้างไว้ขณะแอปที่คลิกกำลังเปิด"
    $name:zh-TW: "點選的應用程式開啟時保持顯示"
    $description: After clicking an app that isn't open, the taskbar waits for it to open (and bounce) before hiding. Only with the hiding of the group above
    $description:pt-BR: Depois de clicar num app que não está aberto, a barra espera ele abrir (e pular) antes de se esconder. Só com o esconder do grupo acima
    $description:zh-CN: 点击一个未打开的应用后，任务栏会等它打开（并跳动）后再隐藏。仅在上面分组的隐藏开启时有效
    $description:de-DE: Nach dem Klick auf eine nicht geöffnete App wartet die Taskleiste, bis sie startet (und hüpft), bevor sie sich ausblendet. Nur mit dem Ausblenden der Gruppe oben
    $description:es: Tras hacer clic en una app que no está abierta, la barra de tareas espera a que se abra (y rebote) antes de ocultarse. Solo con el ocultado del grupo de arriba
    $description:ru-RU: После нажатия на неоткрытое приложение панель задач ждёт его открытия (и подпрыгивания) и только потом скрывается. Только при скрытии из группы выше
    $description:ja-JP: 開いていないアプリをクリックした後、タスクバーはそのアプリが開く（とバウンスする）まで待ってから隠れます。上のグループの自動非表示がオンのときのみ
    $description:vi-VN: "Khi bấm mở một ứng dụng chưa chạy, thanh tác vụ đợi cửa sổ xuất hiện và hiển thị hiệu ứng nảy trước khi tự ẩn. Cần bật Tự động ẩn thanh tác vụ ở nhóm trên"
    $description:fr-FR: "Après un clic sur une app qui n'est pas ouverte, la barre des tâches attend son ouverture (et ses rebonds) avant de se masquer. Uniquement avec le masquage du groupe ci-dessus"
    $description:tr-TR: "Açık olmayan bir uygulamaya tıkladıktan sonra görev çubuğu, gizlenmeden önce uygulamanın açılmasını (ve zıplamasını) bekler. Yalnızca yukarıdaki gruptaki gizleme ile"
    $description:ko-KR: "열려 있지 않은 앱을 클릭하면 작업 표시줄이 앱이 열릴 때까지(그리고 튀어 오를 때까지) 기다린 뒤 숨겨져요. 위 그룹의 숨기기에서만 적용돼요"
    $description:id-ID: "Setelah mengklik aplikasi yang belum terbuka, bilah tugas menunggu aplikasi terbuka (dan memantul) sebelum disembunyikan. Hanya dengan penyembunyian dari grup di atas"
    $description:pl-PL: "Po kliknięciu nieotwartej aplikacji pasek zadań czeka, aż się otworzy (i podskoczy), zanim się schowa. Tylko z ukrywaniem z grupy powyżej"
    $description:th-TH: "หลังคลิกแอปที่ยังไม่เปิด ทาสก์บาร์จะรอให้แอปเปิด (และเด้ง) ก่อนซ่อน เฉพาะเมื่อใช้การซ่อนของกลุ่มด้านบน"
    $description:zh-TW: "點選一個尚未開啟的應用程式後，工作列會等它開啟（並跳動）後再隱藏。僅在上方群組的隱藏開啟時有效"
  - keepOpenDuration: 1500
    $name: How long it stays after the app opens (ms)
    $name:pt-BR: Quanto tempo ela fica depois que o app abre (ms)
    $name:zh-CN: 应用打开后保持多久（毫秒）
    $name:de-DE: Wie lange sie nach dem Start der App bleibt (ms)
    $name:es: Cuánto se queda tras abrirse la app (ms)
    $name:ru-RU: Как долго остаётся после открытия приложения (мс)
    $name:ja-JP: アプリが開いてから表示を続ける時間 (ms)
    $name:vi-VN: "Thời gian hiển thị thêm sau khi ứng dụng mở (ms)"
    $name:fr-FR: "Durée pendant laquelle elle reste après l'ouverture de l'app (ms)"
    $name:tr-TR: "Uygulama açıldıktan sonra ne kadar kalır (ms)"
    $name:ko-KR: "앱이 열린 뒤 머무는 시간 (ms)"
    $name:id-ID: "Berapa lama tetap tampil setelah aplikasi terbuka (ms)"
    $name:pl-PL: "Jak długo zostaje po otwarciu aplikacji (ms)"
    $name:th-TH: "แสดงค้างนานเท่าใดหลังแอปเปิด (มิลลิวินาที)"
    $name:zh-TW: "應用程式開啟後保持多久（毫秒）"
    $description: Enough to see the bounces. Only with the option above on (0-5000, default 1500)
    $description:pt-BR: O suficiente para ver os pulos. Só com a opção acima ligada (0-5000, padrão 1500)
    $description:zh-CN: 足够看到跳动。仅在上面的选项开启时有效（0-5000，默认 1500）
    $description:de-DE: Genug, um das Hüpfen zu sehen. Nur mit eingeschalteter Option oben (0-5000, Standard 1500)
    $description:es: Suficiente para ver los rebotes. Solo con la opción de arriba activada (0-5000, predeterminado 1500)
    $description:ru-RU: Достаточно, чтобы увидеть подпрыгивания. Только при включённом параметре выше (0-5000, по умолчанию 1500)
    $description:ja-JP: バウンスが見える程度の長さです。上のオプションがオンのときのみ（0-5000、既定値 1500）
    $description:vi-VN: "Giữ thanh tác vụ hiển thị thêm để thấy trọn hiệu ứng nảy. Chỉ có tác dụng khi bật tùy chọn ngay phía trên (0–5000, mặc định 1500)"
    $description:fr-FR: "Assez pour voir les rebonds. Uniquement avec l'option ci-dessus activée (0-5000, par défaut 1500)"
    $description:tr-TR: "Zıplamaları görmeye yetecek kadar. Yalnızca yukarıdaki seçenek açıkken (0-5000, varsayılan 1500)"
    $description:ko-KR: "튀어 오르는 모습을 볼 수 있을 만큼의 시간이에요. 위 옵션이 켜져 있을 때만 적용돼요 (0–5000, 기본값 1500)"
    $description:id-ID: "Cukup untuk melihat pantulannya. Hanya jika opsi di atas aktif (0-5000, default 1500)"
    $description:pl-PL: "Tyle, by zobaczyć podskoki. Tylko z włączoną opcją powyżej (0-5000, domyślnie 1500)"
    $description:th-TH: "นานพอให้เห็นการเด้ง เฉพาะเมื่อเปิดตัวเลือกด้านบน (0-5000 ค่าเริ่มต้น 1500)"
    $description:zh-TW: "足以看到跳動。僅在上方選項開啟時有效（0-5000，預設 1500）"
  $name: App icons (dock and transparent taskbar)
  $name:pt-BR: Ícones dos apps (dock e barra transparente)
  $name:zh-CN: 应用图标（程序坞和透明任务栏）
  $name:de-DE: App-Symbole (Dock und transparente Taskleiste)
  $name:es: Iconos de apps (dock y barra de tareas transparente)
  $name:ru-RU: Значки приложений (док и прозрачная панель задач)
  $name:ja-JP: アプリのアイコン（Dock と透明タスクバー）
  $name:vi-VN: "Biểu tượng ứng dụng (Dock và thanh tác vụ trong suốt)"
  $name:fr-FR: "Icônes des apps (dock et barre des tâches transparente)"
  $name:tr-TR: "Uygulama simgeleri (dock ve saydam görev çubuğu)"
  $name:ko-KR: "앱 아이콘 (Dock 및 투명 작업 표시줄)"
  $name:id-ID: "Ikon aplikasi (dok dan bilah tugas transparan)"
  $name:pl-PL: "Ikony aplikacji (dock i przezroczysty pasek zadań)"
  $name:th-TH: "ไอคอนแอป (Dock และทาสก์บาร์แบบโปร่งใส)"
  $name:zh-TW: "應用程式圖示（Dock 和透明工作列）"
  $description: Only for the "Dock" and "Windows taskbar, transparent" choices above (and "only the apps" with its option below on)
  $description:pt-BR: Só para as opções "Dock" e "Barra do Windows transparente" acima (e "só com os apps" com a opção dela abaixo ligada)
  $description:zh-CN: 仅适用于上面的"程序坞"和"Windows 任务栏，透明"选项（开启下面的选项时也适用于"只显示应用"）
  $description:de-DE: Nur für die Auswahl "Dock" und "Windows-Taskleiste, transparent" oben (und "nur die Apps" mit ihrer Option unten eingeschaltet)
  $description:es: Solo para las opciones "Dock" y "Barra de tareas de Windows, transparente" de arriba (y "solo las apps" con su opción de abajo activada)
  $description:ru-RU: Только для вариантов «Док» и «Панель задач Windows, прозрачная» выше (и «только приложения» при включённом параметре ниже)
  $description:ja-JP: 上の「Dock」と「Windows タスクバー、透明」の選択肢のみ（下のオプションがオンなら「アプリのみ」も）
  $description:vi-VN: "Áp dụng cho Dock và thanh tác vụ trong suốt. Chế độ chỉ hiện ứng dụng cũng được hỗ trợ nếu bật tùy chọn tương ứng bên dưới"
  $description:fr-FR: "Uniquement pour les choix \"Dock\" et \"Barre des tâches Windows, transparente\" ci-dessus (et \"seulement les apps\" avec son option ci-dessous activée)"
  $description:tr-TR: "Yalnızca yukarıdaki \"Dock\" ve \"Windows görev çubuğu, saydam\" seçenekleri için (ve aşağıdaki seçeneği açıksa \"yalnızca uygulamalar\" için)"
  $description:ko-KR: "위의 \"Dock\"과 \"Windows 작업 표시줄, 투명\" 선택에만 적용돼요(아래 옵션을 켠 \"앱만 표시\"도 포함)"
  $description:id-ID: "Hanya untuk pilihan \"Dok\" dan \"Bilah tugas Windows, transparan\" di atas (dan \"hanya aplikasi\" jika opsinya di bawah aktif)"
  $description:pl-PL: "Tylko dla opcji „Dock” i „Pasek zadań Windows, przezroczysty” powyżej (oraz „tylko aplikacje” z włączoną opcją poniżej)"
  $description:th-TH: "เฉพาะตัวเลือก \"Dock\" และ \"ทาสก์บาร์ Windows แบบโปร่งใส\" ด้านบน (และ \"แสดงเฉพาะแอป\" เมื่อเปิดตัวเลือกด้านล่าง)"
  $description:zh-TW: "僅適用於上方的「Dock」和「Windows 工作列，透明」選項（開啟下方選項時也適用於「只顯示應用程式」）"
- dock:
  - iconSize: 32
    $name: Icon size (px)
    $name:pt-BR: Tamanho dos ícones (px)
    $name:zh-CN: 图标大小（像素）
    $name:de-DE: Symbolgröße (px)
    $name:es: Tamaño de iconos (px)
    $name:ru-RU: Размер значков (px)
    $name:ja-JP: アイコンのサイズ (px)
    $name:vi-VN: "Kích thước biểu tượng (px)"
    $name:fr-FR: "Taille des icônes (px)"
    $name:tr-TR: "Simge boyutu (px)"
    $name:ko-KR: "아이콘 크기 (px)"
    $name:id-ID: "Ukuran ikon (px)"
    $name:pl-PL: "Rozmiar ikon (px)"
    $name:th-TH: "ขนาดไอคอน (px)"
    $name:zh-TW: "圖示大小（像素）"
    $description: At rest, like on macOS; the dock's height and margins follow them. When the taskbar doesn't hide itself, the dock at rest fits in the taskbar's height (only the magnified icons go over the windows), so its icons may be smaller (24-64, default 32)
    $description:pt-BR: Em repouso, como no macOS; a altura e as margens da dock acompanham. Quando a barra não se esconde sozinha, a dock em repouso cabe na altura da barra (só os ícones ampliados passam por cima das janelas), então os ícones podem ficar menores (24-64, padrão 32)
    $description:zh-CN: 静止时的大小，像 macOS 一样；程序坞的高度和边距随之变化。任务栏不自动隐藏时，静止的程序坞会放进任务栏的高度内（只有放大的图标会盖住窗口），所以图标可能更小（24-64，默认 32）
    $description:de-DE: In Ruhe, wie unter macOS; Höhe und Ränder des Docks richten sich danach. Wenn sich die Taskleiste nicht selbst ausblendet, passt das Dock in Ruhe in die Taskleistenhöhe (nur die vergrößerten Symbole ragen über die Fenster), daher können die Symbole kleiner sein (24-64, Standard 32)
    $description:es: En reposo, como en macOS; la altura y los márgenes del dock los siguen. Si la barra de tareas no se oculta sola, el dock en reposo cabe en la altura de la barra (solo los iconos ampliados pasan por encima de las ventanas), por lo que sus iconos pueden ser más pequeños (24-64, predeterminado 32)
    $description:ru-RU: В покое, как в macOS; высота и поля дока следуют за ними. Если панель задач не скрывается сама, док в покое вписывается в высоту панели задач (поверх окон выходят только увеличенные значки), поэтому значки могут быть меньше (24-64, по умолчанию 32)
    $description:ja-JP: 通常時のサイズ（macOS と同様）。Dock の高さと余白もそれに合わせて変わります。タスクバーが自動で隠れない場合、通常時の Dock はタスクバーの高さに収まる（拡大したアイコンだけがウィンドウの上に出る）ため、アイコンが小さくなることがあります（24-64、既定値 32）
    $description:vi-VN: "Kích thước biểu tượng khi chưa phóng đại; chiều cao và lề Dock được điều chỉnh theo. Nếu tắt tự động ẩn, Dock thu vừa chiều cao thanh tác vụ Windows nên biểu tượng có thể nhỏ hơn giá trị đã đặt; chỉ biểu tượng đang phóng đại mới vượt lên vùng cửa sổ (24–64, mặc định 32)"
    $description:fr-FR: "Au repos, comme sur macOS ; la hauteur et les marges du dock les suivent. Quand la barre des tâches ne se masque pas, le dock au repos tient dans la hauteur de la barre des tâches (seules les icônes agrandies passent sur les fenêtres), donc ses icônes peuvent être plus petites (24-64, par défaut 32)"
    $description:tr-TR: "Dinlenme halinde, macOS'taki gibi; dock'un yüksekliği ve kenar boşlukları bunlara uyar. Görev çubuğu kendini gizlemiyorsa, dinlenme halindeki dock görev çubuğunun yüksekliğine sığar (yalnızca büyütülen simgeler pencerelerin üzerine çıkar), bu yüzden simgeleri daha küçük olabilir (24-64, varsayılan 32)"
    $description:ko-KR: "macOS처럼 평상시 크기예요. Dock의 높이와 여백이 이에 맞춰져요. 작업 표시줄이 자동으로 숨겨지지 않을 때는 평상시 Dock이 작업 표시줄 높이에 맞고(확대된 아이콘만 창 위로 올라가요) 아이콘이 더 작아질 수 있어요 (24–64, 기본값 32)"
    $description:id-ID: "Saat diam, seperti di macOS; tinggi dan margin dok mengikutinya. Jika bilah tugas tidak menyembunyikan diri, dok saat diam muat dalam tinggi bilah tugas (hanya ikon yang membesar yang melewati jendela), jadi ikonnya bisa lebih kecil (24-64, default 32)"
    $description:pl-PL: "W spoczynku, jak w macOS; wysokość i marginesy docka idą za nim. Gdy pasek zadań się nie chowa, dock w spoczynku mieści się w wysokości paska zadań (tylko powiększone ikony wychodzą nad okna), więc jego ikony mogą być mniejsze (24-64, domyślnie 32)"
    $description:th-TH: "ขณะพัก แบบ macOS ความสูงและระยะขอบของ Dock จะปรับตาม เมื่อทาสก์บาร์ไม่ซ่อนตัวเอง Dock ขณะพักจะพอดีกับความสูงของทาสก์บาร์ (เฉพาะไอคอนที่ขยายจะเลยขึ้นไปทับหน้าต่าง) ไอคอนจึงอาจเล็กลง (24-64 ค่าเริ่มต้น 32)"
    $description:zh-TW: "靜止時的大小，像 macOS 一樣；Dock 的高度和邊距會隨之變化。工作列不自動隱藏時，靜止的 Dock 會放進工作列的高度內（只有放大的圖示會蓋住視窗），所以圖示可能更小（24-64，預設 32）"
  - iconGap: 8
    $name: Space between icons (px)
    $name:pt-BR: Espaço entre os ícones (px)
    $name:zh-CN: 图标间距（像素）
    $name:de-DE: Abstand zwischen Symbolen (px)
    $name:es: Espacio entre iconos (px)
    $name:ru-RU: Расстояние между значками (px)
    $name:ja-JP: アイコンの間隔 (px)
    $name:vi-VN: "Khoảng cách giữa các biểu tượng (px)"
    $name:fr-FR: "Espace entre les icônes (px)"
    $name:tr-TR: "Simgeler arası boşluk (px)"
    $name:ko-KR: "아이콘 간격 (px)"
    $name:id-ID: "Jarak antar ikon (px)"
    $name:pl-PL: "Odstęp między ikonami (px)"
    $name:th-TH: "ระยะห่างระหว่างไอคอน (px)"
    $name:zh-TW: "圖示間距（像素）"
    $description: The dock gets wider with it (0-32, default 8)
    $description:pt-BR: A dock fica mais larga junto (0-32, padrão 8)
    $description:zh-CN: 程序坞会随之变宽（0-32，默认 8）
    $description:de-DE: Das Dock wird dadurch breiter (0-32, Standard 8)
    $description:es: El dock se hace más ancho con él (0-32, predeterminado 8)
    $description:ru-RU: Док становится шире вместе с ним (0-32, по умолчанию 8)
    $description:ja-JP: これに合わせて Dock も広くなります（0-32、既定値 8）
    $description:vi-VN: "Tăng khoảng cách sẽ làm Dock rộng hơn (0–32, mặc định 8)"
    $description:fr-FR: "Le dock s'élargit avec elle (0-32, par défaut 8)"
    $description:tr-TR: "Dock bununla genişler (0-32, varsayılan 8)"
    $description:ko-KR: "이 값이 클수록 Dock이 넓어져요 (0–32, 기본값 8)"
    $description:id-ID: "Dok menjadi lebih lebar karenanya (0-32, default 8)"
    $description:pl-PL: "Dock robi się przez to szerszy (0-32, domyślnie 8)"
    $description:th-TH: "Dock จะกว้างขึ้นตาม (0-32 ค่าเริ่มต้น 8)"
    $description:zh-TW: "Dock 會隨之變寬（0-32，預設 8）"
  - bottomGap: 2
    $name: Gap at the bottom (px)
    $name:pt-BR: Espaço embaixo (px)
    $name:zh-CN: 底部间距（像素）
    $name:de-DE: Abstand unten (px)
    $name:es: Espacio inferior (px)
    $name:ru-RU: Отступ снизу (px)
    $name:ja-JP: 下端の余白 (px)
    $name:vi-VN: "Khoảng cách đến mép dưới (px)"
    $name:fr-FR: "Écart en bas (px)"
    $name:tr-TR: "Alttaki boşluk (px)"
    $name:ko-KR: "아래쪽 간격 (px)"
    $name:id-ID: "Jarak di bawah (px)"
    $name:pl-PL: "Odstęp od dołu (px)"
    $name:th-TH: "ระยะห่างด้านล่าง (px)"
    $name:zh-TW: "底部間距（像素）"
    $description: Between the dock and the bottom edge of the screen (0-24, default 2)
    $description:pt-BR: Entre a dock e a borda de baixo da tela (0-24, padrão 2)
    $description:zh-CN: 程序坞与屏幕底部边缘之间的距离（0-24，默认 2）
    $description:de-DE: Zwischen dem Dock und dem unteren Bildschirmrand (0-24, Standard 2)
    $description:es: Entre el dock y el borde inferior de la pantalla (0-24, predeterminado 2)
    $description:ru-RU: Между доком и нижним краем экрана (0-24, по умолчанию 2)
    $description:ja-JP: Dock と画面の下端の間（0-24、既定値 2）
    $description:vi-VN: "Khoảng trống giữa đáy Dock và mép dưới màn hình (0–24, mặc định 2)"
    $description:fr-FR: "Entre le dock et le bord inférieur de l'écran (0-24, par défaut 2)"
    $description:tr-TR: "Dock ile ekranın alt kenarı arasında (0-24, varsayılan 2)"
    $description:ko-KR: "Dock과 화면 아래쪽 가장자리 사이예요 (0–24, 기본값 2)"
    $description:id-ID: "Antara dok dan tepi bawah layar (0-24, default 2)"
    $description:pl-PL: "Między dockiem a dolną krawędzią ekranu (0-24, domyślnie 2)"
    $description:th-TH: "ระหว่าง Dock กับขอบล่างของหน้าจอ (0-24 ค่าเริ่มต้น 2)"
    $description:zh-TW: "Dock 與螢幕底部邊緣之間的距離（0-24，預設 2）"
  - cornerRadius: 22
    $name: Corner roundness (px)
    $name:pt-BR: Arredondamento dos cantos (px)
    $name:zh-CN: 圆角大小（像素）
    $name:de-DE: Eckenrundung (px)
    $name:es: Redondez de las esquinas (px)
    $name:ru-RU: Скругление углов (px)
    $name:ja-JP: 角の丸み (px)
    $name:vi-VN: "Độ bo góc Dock (px)"
    $name:fr-FR: "Arrondi des coins (px)"
    $name:tr-TR: "Köşe yuvarlaklığı (px)"
    $name:ko-KR: "모서리 둥글기 (px)"
    $name:id-ID: "Kebulatan sudut (px)"
    $name:pl-PL: "Zaokrąglenie rogów (px)"
    $name:th-TH: "ความโค้งของมุม (px)"
    $name:zh-TW: "圓角大小（像素）"
    $description: 0 is square, 32 is very round (0-32, default 22)
    $description:pt-BR: 0 é quadrado, 32 é bem arredondado (0-32, padrão 22)
    $description:zh-CN: 0 为直角，32 为很圆（0-32，默认 22）
    $description:de-DE: 0 ist eckig, 32 sehr rund (0-32, Standard 22)
    $description:es: 0 es cuadrado, 32 muy redondo (0-32, predeterminado 22)
    $description:ru-RU: 0 — прямые, 32 — очень круглые (0-32, по умолчанию 22)
    $description:ja-JP: 0 は直角、32 は非常に丸い（0-32、既定値 22）
    $description:vi-VN: "Đặt 0 để dùng góc vuông, 32 để bo tròn tối đa (0–32, mặc định 22)"
    $description:fr-FR: "0 est carré, 32 est très arrondi (0-32, par défaut 22)"
    $description:tr-TR: "0 köşeli, 32 çok yuvarlaktır (0-32, varsayılan 22)"
    $description:ko-KR: "0은 각진 모양, 32는 아주 둥근 모양이에요 (0–32, 기본값 22)"
    $description:id-ID: "0 berarti persegi, 32 sangat bulat (0-32, default 22)"
    $description:pl-PL: "0 to kwadrat, 32 bardzo okrągłe (0-32, domyślnie 22)"
    $description:th-TH: "0 คือเหลี่ยม 32 คือโค้งมาก (0-32 ค่าเริ่มต้น 22)"
    $description:zh-TW: "0 為直角，32 為很圓（0-32，預設 22）"
  - maxWidth: 0
    $name: Widest the dock gets (% of the screen)
    $name:pt-BR: Largura máxima da dock (% da tela)
    $name:zh-CN: 程序坞的最大宽度（屏幕的 %）
    $name:de-DE: Größte Breite des Docks (% des Bildschirms)
    $name:es: Ancho máximo del dock (% de la pantalla)
    $name:ru-RU: Наибольшая ширина дока (% экрана)
    $name:ja-JP: Dock の最大幅（画面の %）
    $name:vi-VN: "Chiều rộng tối đa của Dock (% màn hình)"
    $name:fr-FR: "Largeur maximale du dock (% de l'écran)"
    $name:tr-TR: "Dock'un en geniş hali (ekranın %'si)"
    $name:ko-KR: "Dock의 최대 너비 (화면의 %)"
    $name:id-ID: "Lebar maksimum dok (% layar)"
    $name:pl-PL: "Największa szerokość docka (% ekranu)"
    $name:th-TH: "ความกว้างสูงสุดของ Dock (% ของหน้าจอ)"
    $name:zh-TW: "Dock 的最大寬度（螢幕的 %）"
    $description: With more apps than fit, the dock stays this wide, like a box; the apps past its ends are cut off and the mouse wheel over it scrolls them. 0 is no limit (0 or 30-100, default 0)
    $description:pt-BR: Com mais apps do que cabem, a dock fica com essa largura, como uma caixa; os apps além das pontas ficam cortados e a roda do mouse sobre ela os rola. 0 é sem limite (0 ou 30-100, padrão 0)
    $description:zh-CN: 应用多到放不下时，程序坞保持这个宽度，像一个收纳盒；超出两端的应用被裁掉，在其上滚动鼠标滚轮即可滚动它们。0 为不限制（0 或 30-100，默认 0）
    $description:de-DE: Bei mehr Apps, als hineinpassen, bleibt das Dock so breit wie eine Box; die Apps hinter seinen Enden werden abgeschnitten und das Mausrad darüber scrollt sie. 0 ist ohne Grenze (0 oder 30-100, Standard 0)
    $description:es: Con más apps de las que caben, el dock se queda así de ancho, como una caja; las apps más allá de sus extremos se cortan y la rueda del ratón sobre él las desplaza. 0 es sin límite (0 o 30-100, predeterminado 0)
    $description:ru-RU: Если приложений больше, чем помещается, док остаётся такой ширины, как коробка; приложения за его краями обрезаются, а колесо мыши над ним их прокручивает. 0 — без ограничения (0 или 30-100, по умолчанию 0)
    $description:ja-JP: アプリが収まりきらないとき、Dock はこの幅のまま箱のようになり、端からはみ出たアプリは切り取られ、上でマウス ホイールを回すとスクロールします。0 は制限なし（0 または 30-100、既定値 0）
    $description:vi-VN: "Giới hạn chiều rộng Dock. Khi không đủ chỗ, các ứng dụng ngoài vùng hiển thị được ẩn; lăn chuột trên Dock để cuộn đến chúng. Đặt 0 để không giới hạn (0 hoặc 30–100, mặc định 0)"
    $description:fr-FR: "Avec plus d'apps qu'il n'en tient, le dock garde cette largeur, comme une boîte ; les apps au-delà de ses extrémités sont coupées et la molette de la souris dessus les fait défiler. 0 est sans limite (0 ou 30-100, par défaut 0)"
    $description:tr-TR: "Sığandan fazla uygulama olunca dock bu genişlikte kalır, bir kutu gibi; uçlarından taşan uygulamalar kesilir ve üzerinde fare tekerleği onları kaydırır. 0 sınır yok demektir (0 ya da 30-100, varsayılan 0)"
    $description:ko-KR: "들어갈 수 있는 것보다 앱이 많으면 Dock은 이 너비를 유지해요. 양 끝을 넘는 앱은 잘리고 그 위에서 마우스 휠로 스크롤해요. 0은 제한 없음이에요 (0 또는 30–100, 기본값 0)"
    $description:id-ID: "Dengan lebih banyak aplikasi daripada yang muat, dok tetap selebar ini, seperti kotak; aplikasi di luar ujungnya terpotong dan roda mouse di atasnya menggulirnya. 0 berarti tanpa batas (0 atau 30-100, default 0)"
    $description:pl-PL: "Gdy aplikacji jest więcej, niż się mieści, dock zostaje tej szerokości, jak pudełko; aplikacje za jego końcami są ucięte, a kółko myszy nad nim je przewija. 0 to bez limitu (0 lub 30-100, domyślnie 0)"
    $description:th-TH: "เมื่อแอปมีมากกว่าที่พอดี Dock จะกว้างเท่านี้เหมือนกล่อง แอปที่เลยปลายจะถูกตัด และหมุนลูกกลิ้งเมาส์บน Dock เพื่อเลื่อนดู 0 คือไม่จำกัด (0 หรือ 30-100 ค่าเริ่มต้น 0)"
    $description:zh-TW: "應用程式多到放不下時，Dock 會維持這個寬度，像一個收納盒；超出兩端的應用程式會被裁掉，在上面轉動滑鼠滾輪即可捲動。0 為不限制（0 或 30-100，預設 0）"
  - background: true
    $name: Background behind the icons
    $name:pt-BR: Fundo atrás dos ícones
    $name:zh-CN: 图标后面的背景
    $name:de-DE: Hintergrund hinter den Symbolen
    $name:es: Fondo detrás de los iconos
    $name:ru-RU: Фон за значками
    $name:ja-JP: アイコンの背景
    $name:vi-VN: "Hiện nền Dock"
    $name:fr-FR: "Arrière-plan derrière les icônes"
    $name:tr-TR: "Simgelerin arkasındaki zemin"
    $name:ko-KR: "아이콘 뒤의 배경"
    $name:id-ID: "Latar di belakang ikon"
    $name:pl-PL: "Tło za ikonami"
    $name:th-TH: "พื้นหลังด้านหลังไอคอน"
    $name:zh-TW: "圖示後方的背景"
    $description: The rounded shelf with its thin edge (also around the tray). Off, only the icons show, with the same sizes and magnification
    $description:pt-BR: A base arredondada com a borda fina (também em volta da bandeja). Desligado, só os ícones aparecem, com os mesmos tamanhos e a mesma ampliação
    $description:zh-CN: 带细边框的圆角底座（托盘周围也有）。关闭后只显示图标，大小和放大效果不变
    $description:de-DE: Das abgerundete Regal mit dünnem Rand (auch um den Infobereich). Aus, werden nur die Symbole mit denselben Größen und derselben Vergrößerung angezeigt
    $description:es: El estante redondeado con su borde fino (también alrededor de la bandeja). Desactivado, solo se ven los iconos, con los mismos tamaños y ampliación
    $description:ru-RU: Скруглённая подложка с тонкой рамкой (также вокруг области уведомлений). Если выключено, показываются только значки, с теми же размерами и увеличением
    $description:ja-JP: 細い縁取りのある角丸の台座（トレイの周りにも）。オフにするとアイコンだけが表示され、サイズと拡大は同じです
    $description:vi-VN: "Hiện nền bo góc và viền mảnh phía sau các biểu tượng, kể cả khu vực khay hệ thống. Khi tắt, chỉ hiện biểu tượng; kích thước và hiệu ứng phóng đại được giữ nguyên"
    $description:fr-FR: "L'étagère arrondie avec son fin contour (aussi autour de la zone de notification). Désactivé, seules les icônes s'affichent, avec les mêmes tailles et le même agrandissement"
    $description:tr-TR: "İnce kenarlı yuvarlak raf (tepsinin etrafında da). Kapalıyken yalnızca simgeler görünür, aynı boyut ve büyütmeyle"
    $description:ko-KR: "얇은 테두리가 있는 둥근 선반이에요(트레이 주변에도 표시돼요). 끄면 아이콘만 표시되며 크기와 확대는 그대로예요"
    $description:id-ID: "Rak membulat dengan tepi tipisnya (juga di sekitar tray). Jika nonaktif, hanya ikon yang tampil, dengan ukuran dan pembesaran yang sama"
    $description:pl-PL: "Zaokrąglona półka z cienką krawędzią (także wokół obszaru powiadomień). Wyłączone: widać tylko ikony, z tymi samymi rozmiarami i powiększeniem"
    $description:th-TH: "ชั้นวางขอบมนพร้อมเส้นขอบบาง (รวมรอบถาดระบบด้วย) หากปิด จะเห็นเฉพาะไอคอน ด้วยขนาดและการขยายเท่าเดิม"
    $description:zh-TW: "帶細邊框的圓角底座（系統匣周圍也有）。關閉後只顯示圖示，大小和放大效果不變"
  - backgroundOpacity: 50
    $name: Background color (%)
    $name:pt-BR: Cor do fundo (%)
    $name:zh-CN: 背景颜色（%）
    $name:de-DE: Hintergrundfarbe (%)
    $name:es: Color de fondo (%)
    $name:ru-RU: Цвет фона (%)
    $name:ja-JP: 背景の色 (%)
    $name:vi-VN: "Độ đục của nền Dock (%)"
    $name:fr-FR: "Couleur de l'arrière-plan (%)"
    $name:tr-TR: "Zemin rengi (%)"
    $name:ko-KR: "배경 색 (%)"
    $name:id-ID: "Warna latar (%)"
    $name:pl-PL: "Kolor tła (%)"
    $name:th-TH: "สีพื้นหลัง (%)"
    $name:zh-TW: "背景顏色（%）"
    $description: How much color the background has, in the theme's color; 0 is see-through (only its edge shows), 100 is solid (0-100, default 50)
    $description:pt-BR: Quanto de cor o fundo tem, na cor do tema; 0 é transparente (só a borda aparece), 100 é sólido (0-100, padrão 50)
    $description:zh-CN: 背景的颜色有多浓，使用主题颜色；0 为透明（只显示边框），100 为纯色（0-100，默认 50）
    $description:de-DE: Wie viel Farbe der Hintergrund hat, in der Farbe des Designs; 0 ist durchsichtig (nur der Rand ist sichtbar), 100 deckend (0-100, Standard 50)
    $description:es: Cuánto color tiene el fondo, en el color del tema; 0 es transparente (solo se ve su borde), 100 sólido (0-100, predeterminado 50)
    $description:ru-RU: Насколько фон окрашен цветом темы; 0 — прозрачный (виден только край), 100 — сплошной (0-100, по умолчанию 50)
    $description:ja-JP: 背景にテーマの色をどれだけ付けるか。0 は透明（縁のみ表示）、100 は不透明（0-100、既定値 50）
    $description:vi-VN: "Độ đục của màu nền Dock theo giao diện đang dùng. 0 là trong suốt hoàn toàn, chỉ còn viền; 100 là không trong suốt (0–100, mặc định 50)"
    $description:fr-FR: "Quantité de couleur de l'arrière-plan, dans la couleur du thème ; 0 est transparent (seul son contour s'affiche), 100 est opaque (0-100, par défaut 50)"
    $description:tr-TR: "Zeminde temanın renginden ne kadar olduğu; 0 saydamdır (yalnızca kenarı görünür), 100 düzdür (0-100, varsayılan 50)"
    $description:ko-KR: "배경에 테마 색이 얼마나 들어가는지예요. 0은 투명(테두리만 표시), 100은 불투명이에요 (0–100, 기본값 50)"
    $description:id-ID: "Seberapa banyak warna pada latar, dengan warna tema; 0 tembus pandang (hanya tepinya yang tampil), 100 solid (0-100, default 50)"
    $description:pl-PL: "Ile koloru ma tło, w kolorze motywu; 0 to przezroczyste (widać tylko krawędź), 100 to pełne (0-100, domyślnie 50)"
    $description:th-TH: "พื้นหลังมีสีมากแค่ไหน ตามสีของธีม 0 คือโปร่งใส (เห็นแค่ขอบ) 100 คือทึบ (0-100 ค่าเริ่มต้น 50)"
    $description:zh-TW: "背景的顏色濃度，使用主題顏色；0 為透明（只顯示邊框），100 為實色（0-100，預設 50）"
  - dotIndicator: true
    $name: Dots under open apps
    $name:pt-BR: Pontinhos embaixo dos apps abertos
    $name:zh-CN: 已打开应用下方的圆点
    $name:de-DE: Punkte unter geöffneten Apps
    $name:es: Puntos bajo las apps abiertas
    $name:ru-RU: Точки под открытыми приложениями
    $name:ja-JP: 開いているアプリの下のドット
    $name:vi-VN: "Dấu chấm dưới ứng dụng đang mở"
    $name:fr-FR: "Points sous les apps ouvertes"
    $name:tr-TR: "Açık uygulamaların altında noktalar"
    $name:ko-KR: "열린 앱 아래의 점"
    $name:id-ID: "Titik di bawah aplikasi yang terbuka"
    $name:pl-PL: "Kropki pod otwartymi aplikacjami"
    $name:th-TH: "จุดใต้แอปที่เปิดอยู่"
    $name:zh-TW: "已開啟應用程式下方的圓點"
    $description: Instead of the Windows line
    $description:pt-BR: No lugar do traço do Windows
    $description:zh-CN: 代替 Windows 的横线
    $description:de-DE: Anstelle der Windows-Linie
    $description:es: En lugar de la línea de Windows
    $description:ru-RU: Вместо линии Windows
    $description:ja-JP: Windows の線の代わりに表示します
    $description:vi-VN: "Thay vạch chỉ báo mặc định của Windows bằng dấu chấm"
    $description:fr-FR: "À la place de la ligne de Windows"
    $description:tr-TR: "Windows çizgisi yerine"
    $description:ko-KR: "Windows의 선 대신 표시해요"
    $description:id-ID: "Alih-alih garis Windows"
    $description:pl-PL: "Zamiast linii Windows"
    $description:th-TH: "แทนเส้นของ Windows"
    $description:zh-TW: "取代 Windows 的橫線"
  - separator: false
    $name: Line between pinned and open apps
    $name:pt-BR: Linha entre os apps fixados e os abertos
    $name:zh-CN: 已固定与已打开应用之间的分隔线
    $name:de-DE: Linie zwischen angehefteten und geöffneten Apps
    $name:es: Línea entre las apps fijadas y las abiertas
    $name:ru-RU: Линия между закреплёнными и открытыми приложениями
    $name:ja-JP: 固定アプリと起動中アプリの区切り線
    $name:vi-VN: "Đường kẻ giữa ứng dụng đã ghim và ứng dụng đang mở"
    $name:fr-FR: "Ligne entre les apps épinglées et ouvertes"
    $name:tr-TR: "Sabitlenmiş ve açık uygulamalar arasında çizgi"
    $name:ko-KR: "고정된 앱과 열린 앱 사이의 선"
    $name:id-ID: "Garis antara aplikasi yang disematkan dan yang terbuka"
    $name:pl-PL: "Linia między przypiętymi a otwartymi aplikacjami"
    $name:th-TH: "เส้นคั่นระหว่างแอปที่ปักหมุดกับแอปที่เปิดอยู่"
    $name:zh-TW: "已釘選與已開啟應用程式之間的分隔線"
    $description: A thin vertical line like the one on macOS, after the apps pinned to the taskbar and before the ones open but not pinned. Only for the Dock; it moves with the icons as they grow
    $description:pt-BR: Um traço vertical fino, como no macOS, depois dos apps fixados na barra e antes dos que estão abertos sem estar fixados. Só para a Dock; ele acompanha os ícones quando crescem
    $description:zh-CN: 类似 macOS 的细竖线，位于固定在任务栏的应用之后、已打开但未固定的应用之前。仅用于程序坞；它会随图标放大而移动
    $description:de-DE: Eine dünne senkrechte Linie wie unter macOS, nach den an die Taskleiste angehefteten Apps und vor den geöffneten, aber nicht angehefteten. Nur für das Dock; sie bewegt sich mit den Symbolen mit, wenn diese wachsen
    $description:es: Una línea vertical fina, como en macOS, después de las apps fijadas en la barra de tareas y antes de las abiertas sin fijar. Solo para el dock; se mueve con los iconos cuando crecen
    $description:ru-RU: Тонкая вертикальная линия, как в macOS, после приложений, закреплённых на панели задач, и перед открытыми, но не закреплёнными. Только для дока; она движется вместе со значками, когда они увеличиваются
    $description:ja-JP: macOS のような細い縦線を、タスクバーに固定したアプリの後ろ、固定していない起動中のアプリの前に表示します。Dock のみ。アイコンが拡大するとそれに合わせて動きます
    $description:vi-VN: "Một đường dọc mảnh như trên macOS, đặt sau các ứng dụng đã ghim vào thanh tác vụ và trước các ứng dụng đang mở nhưng chưa ghim. Chỉ áp dụng cho Dock; đường kẻ di chuyển theo biểu tượng khi chúng phóng to"
    $description:fr-FR: "Une fine ligne verticale comme sur macOS, après les apps épinglées à la barre des tâches et avant celles qui sont ouvertes mais non épinglées. Uniquement pour le Dock ; elle bouge avec les icônes quand elles grandissent"
    $description:tr-TR: "macOS'takine benzer ince dikey bir çizgi; görev çubuğuna sabitlenmiş uygulamalardan sonra, açık ama sabitlenmemiş olanlardan önce gelir. Yalnızca Dock için; simgeler büyürken onlarla birlikte hareket eder"
    $description:ko-KR: "macOS처럼 작업 표시줄에 고정된 앱 뒤, 고정되지 않았지만 열려 있는 앱 앞에 가는 세로선이에요. Dock에서만 적용되며 아이콘이 커질 때 함께 움직여요"
    $description:id-ID: "Garis vertikal tipis seperti di macOS, setelah aplikasi yang disematkan ke bilah tugas dan sebelum aplikasi yang terbuka tetapi tidak disematkan. Hanya untuk Dok; garis ikut bergerak saat ikon membesar"
    $description:pl-PL: "Cienka pionowa linia jak w macOS, za aplikacjami przypiętymi do paska zadań i przed otwartymi, ale nieprzypiętymi. Tylko dla Docka; przesuwa się z ikonami, gdy rosną"
    $description:th-TH: "เส้นแนวตั้งบางๆ แบบ macOS หลังแอปที่ปักหมุดไว้บนทาสก์บาร์ และก่อนแอปที่เปิดอยู่แต่ไม่ได้ปักหมุด เฉพาะ Dock เส้นจะเลื่อนตามไอคอนเมื่อขยาย"
    $description:zh-TW: "類似 macOS 的細直線，位於釘選到工作列的應用程式之後、已開啟但未釘選的應用程式之前。僅用於 Dock；它會隨圖示放大而移動"
  - attentionMode: icon
    $name: When an app needs attention with the dock hidden
    $name:pt-BR: Quando um app pede atenção com a dock escondida
    $name:zh-CN: 程序坞隐藏时应用需要注意
    $name:de-DE: Wenn eine App Aufmerksamkeit braucht und das Dock ausgeblendet ist
    $name:es: Cuando una app necesita atención con el dock oculto
    $name:ru-RU: Когда приложение требует внимания при скрытом доке
    $name:ja-JP: Dock が非表示のときにアプリが注意を求めたら
    $name:vi-VN: "Báo hiệu ứng dụng khi Dock đang ẩn"
    $name:fr-FR: "Quand une app demande de l'attention avec le dock masqué"
    $name:tr-TR: "Dock gizliyken bir uygulama dikkat istediğinde"
    $name:ko-KR: "Dock이 숨겨진 상태에서 앱이 주의를 요청할 때"
    $name:id-ID: "Saat aplikasi butuh perhatian ketika dok tersembunyi"
    $name:pl-PL: "Gdy aplikacja wymaga uwagi przy ukrytym docku"
    $name:th-TH: "เมื่อแอปต้องการความสนใจขณะ Dock ซ่อนอยู่"
    $name:zh-TW: "Dock 隱藏時應用程式需要注意"
    $description: An app flashing its taskbar button (a message, a download done) while the dock is hidden
    $description:pt-BR: Um app piscando o botão na barra (uma mensagem, um download pronto) enquanto a dock está escondida
    $description:zh-CN: 程序坞隐藏时，某个应用闪烁它的任务栏按钮（一条消息、一个下载完成）
    $description:de-DE: Eine App, deren Taskleisten-Schaltfläche blinkt (eine Nachricht, ein fertiger Download), während das Dock ausgeblendet ist
    $description:es: Una app cuyo botón de la barra de tareas parpadea (un mensaje, una descarga terminada) mientras el dock está oculto
    $description:ru-RU: Приложение мигает кнопкой на панели задач (сообщение, завершённая загрузка), пока док скрыт
    $description:ja-JP: Dock が非表示の間に、アプリがタスクバーのボタンを点滅させたとき（メッセージ、ダウンロード完了など）
    $description:vi-VN: "Chọn cách báo hiệu khi ứng dụng nhấp nháy nút trên thanh tác vụ, chẳng hạn có tin nhắn hoặc tải xong tệp, trong lúc Dock đang ẩn"
    $description:fr-FR: "Une app dont le bouton clignote dans la barre des tâches (un message, un téléchargement terminé) alors que le dock est masqué"
    $description:tr-TR: "Bir uygulama, dock gizliyken görev çubuğu düğmesini yanıp söndürür (bir mesaj, biten bir indirme)"
    $description:ko-KR: "Dock이 숨겨져 있는 동안 앱이 작업 표시줄 버튼을 깜박일 때예요(메시지, 완료된 다운로드)"
    $description:id-ID: "Aplikasi yang mengedipkan tombol bilah tugasnya (pesan, unduhan selesai) saat dok tersembunyi"
    $description:pl-PL: "Aplikacja migająca przyciskiem na pasku zadań (wiadomość, ukończone pobieranie), gdy dock jest ukryty"
    $description:th-TH: "แอปที่กะพริบปุ่มบนทาสก์บาร์ (ข้อความ ดาวน์โหลดเสร็จ) ขณะ Dock ซ่อนอยู่"
    $description:zh-TW: "Dock 隱藏時，某個應用程式閃爍其工作列按鈕（一則訊息、一個下載完成）"
    $options:
    - icon: Only the app's icon peeks out, bouncing
    - dock: The whole dock shows up
    - none: Nothing
    $options:pt-BR:
    - icon: Só o ícone do app aparece, pulando
    - dock: A dock inteira aparece
    - none: Nada
    $options:zh-CN:
    - icon: 只有应用图标探出并跳动
    - dock: 整个程序坞显示出来
    - none: 什么都不做
    $options:de-DE:
    - icon: Nur das App-Symbol schaut hüpfend hervor
    - dock: Das ganze Dock erscheint
    - none: Nichts
    $options:es:
    - icon: Solo asoma el icono de la app, rebotando
    - dock: Aparece todo el dock
    - none: Nada
    $options:ru-RU:
    - icon: Выглядывает только значок приложения, подпрыгивая
    - dock: Появляется весь док
    - none: Ничего
    $options:ja-JP:
    - icon: アプリのアイコンだけがバウンスしながらのぞく
    - dock: Dock 全体が表示される
    - none: 何もしない
    $options:vi-VN:
    - icon: "Chỉ hiện và nảy biểu tượng ứng dụng"
    - dock: "Hiện toàn bộ Dock"
    - none: "Không báo hiệu"
    $options:fr-FR:
    - icon: "Seule l'icône de l'app apparaît, en rebondissant"
    - dock: "Tout le dock apparaît"
    - none: "Rien"
    $options:tr-TR:
    - icon: "Yalnızca uygulamanın simgesi zıplayarak görünür"
    - dock: "Dock'un tamamı görünür"
    - none: "Hiçbir şey"
    $options:ko-KR:
    - icon: "앱 아이콘만 튀어 오르며 살짝 나타남"
    - dock: "Dock 전체가 나타남"
    - none: "없음"
    $options:id-ID:
    - icon: "Hanya ikon aplikasi yang mengintip, memantul"
    - dock: "Seluruh dok muncul"
    - none: "Tidak ada"
    $options:pl-PL:
    - icon: "Wychyla się tylko ikona aplikacji, podskakując"
    - dock: "Pojawia się cały dock"
    - none: "Nic"
    $options:th-TH:
    - icon: "เฉพาะไอคอนแอปโผล่ออกมาพร้อมเด้ง"
    - dock: "Dock ทั้งหมดแสดงขึ้นมา"
    - none: "ไม่ทำอะไร"
    $options:zh-TW:
    - icon: "只有應用程式圖示探出並跳動"
    - dock: "整個 Dock 顯示出來"
    - none: "不做任何事"
  - hideTray: false
    $name: Hide the clock and the tray from the dock (without the island)
    $name:pt-BR: Esconder o relógio e a bandeja da dock (sem a ilha)
    $name:zh-CN: 从程序坞隐藏时钟和托盘（没有灵动岛时）
    $name:de-DE: Uhr und Infobereich im Dock ausblenden (ohne die Insel)
    $name:es: Ocultar el reloj y la bandeja del dock (sin la isla)
    $name:ru-RU: Скрыть часы и область уведомлений из дока (без острова)
    $name:ja-JP: Dock の時計とトレイを非表示（アイランドなし）
    $name:vi-VN: "Ẩn đồng hồ và khay hệ thống trên Dock khi tắt Island"
    $name:fr-FR: "Masquer l'horloge et la zone de notification du dock (sans l'île)"
    $name:tr-TR: "Saati ve tepsiyi dock'tan gizle (ada olmadan)"
    $name:ko-KR: "Dock에서 시계와 트레이 숨기기 (아일랜드 없이)"
    $name:id-ID: "Sembunyikan jam dan tray dari dok (tanpa pulau)"
    $name:pl-PL: "Ukryj zegar i obszar powiadomień w docku (bez wyspy)"
    $name:th-TH: "ซ่อนนาฬิกาและถาดระบบจาก Dock (เมื่อไม่ใช้เกาะ)"
    $name:zh-TW: "從 Dock 隱藏時鐘和系統匣（未開啟動態島時）"
    $description: Only for the "Dock" choice with the island at the top off. The dock shows only the apps. With the island on, the dock never shows them (the island does), so this changes nothing then
    $description:pt-BR: Só para a opção "Dock" com a ilha no topo desligada. A dock mostra só os apps. Com a ilha ligada, a dock nunca mostra os dois (a ilha mostra), então esta opção não muda nada
    $description:zh-CN: 仅适用于"程序坞"选项，并且顶部灵动岛关闭时：程序坞只显示应用。灵动岛开启时，程序坞从不显示它们（由灵动岛显示），所以这时此选项不起作用
    $description:de-DE: Nur für die Auswahl "Dock" bei ausgeschalteter Insel oben. Das Dock zeigt nur die Apps. Bei eingeschalteter Insel zeigt das Dock sie nie (die Insel tut es), daher ändert dies dann nichts
    $description:es: Solo para la opción "Dock" con la isla arriba desactivada. El dock muestra solo las apps. Con la isla activada, el dock nunca los muestra (lo hace la isla), así que esto no cambia nada entonces
    $description:ru-RU: Только для варианта «Док» при выключенном острове вверху. Док показывает только приложения. При включённом острове док никогда их не показывает (это делает остров), поэтому тогда параметр ничего не меняет
    $description:ja-JP: 上部のアイランドがオフのときの「Dock」専用です。Dock にはアプリだけが表示されます。アイランドがオンのときは Dock には表示されず（アイランドが表示します）、このオプションは何も変更しません
    $description:vi-VN: "Chỉ áp dụng khi dùng Dock và tắt Island, giúp Dock chỉ hiển thị ứng dụng. Khi bật Island, đồng hồ và khay hệ thống luôn được hiển thị trên Island nên tùy chọn này không có tác dụng"
    $description:fr-FR: "Uniquement pour le choix \"Dock\" avec l'île en haut désactivée. Le dock n'affiche que les apps. Avec l'île activée, le dock ne les affiche jamais (l'île s'en charge), donc cela ne change rien alors"
    $description:tr-TR: "Yalnızca üstte ada kapalıyken \"Dock\" seçeneği için. Dock yalnızca uygulamaları gösterir. Ada açıkken dock bunları hiç göstermez (ada gösterir), bu yüzden o zaman hiçbir şey değişmez"
    $description:ko-KR: "상단 아일랜드가 꺼진 상태에서 \"Dock\"을 고른 경우에만 적용돼요. Dock은 앱만 표시해요. 아일랜드가 켜져 있으면 Dock은 시계와 트레이를 표시하지 않으므로(아일랜드가 표시해요) 아무 변화가 없어요"
    $description:id-ID: "Hanya untuk pilihan \"Dok\" dengan pulau di atas nonaktif. Dok hanya menampilkan aplikasi. Dengan pulau aktif, dok tidak pernah menampilkannya (pulau yang menampilkan), jadi opsi ini tidak mengubah apa pun saat itu"
    $description:pl-PL: "Tylko dla opcji „Dock” z wyłączoną wyspą u góry. Dock pokazuje wtedy tylko aplikacje. Z włączoną wyspą dock nigdy ich nie pokazuje (robi to wyspa), więc wtedy ta opcja nic nie zmienia"
    $description:th-TH: "เฉพาะตัวเลือก \"Dock\" ที่ปิดเกาะด้านบนไว้ Dock จะแสดงเฉพาะแอป เมื่อเปิดเกาะ Dock จะไม่แสดงสิ่งเหล่านี้อยู่แล้ว (เกาะแสดงแทน) ตัวเลือกนี้จึงไม่มีผลในกรณีนั้น"
    $description:zh-TW: "僅適用於「Dock」選項，且頂端動態島關閉時：Dock 只顯示應用程式。動態島開啟時，Dock 從不顯示它們（由動態島顯示），所以這時此選項沒有作用"
  $name: Dock look (dock only)
  $name:pt-BR: Visual da dock (só para a dock)
  $name:zh-CN: 程序坞外观（仅程序坞）
  $name:de-DE: Dock-Aussehen (nur Dock)
  $name:es: Aspecto del dock (solo dock)
  $name:ru-RU: Вид дока (только для дока)
  $name:ja-JP: Dock の外観（Dock のみ）
  $name:vi-VN: "Giao diện Dock"
  $name:fr-FR: "Apparence du dock (dock uniquement)"
  $name:tr-TR: "Dock görünümü (yalnızca dock)"
  $name:ko-KR: "Dock 모양 (Dock 전용)"
  $name:id-ID: "Tampilan dok (hanya dok)"
  $name:pl-PL: "Wygląd docka (tylko dock)"
  $name:th-TH: "รูปลักษณ์ Dock (เฉพาะ Dock)"
  $name:zh-TW: "Dock 外觀（僅 Dock）"
  $description: Only for the "Dock" choice above
  $description:pt-BR: Só para a opção "Dock" acima
  $description:zh-CN: 仅适用于上面的"程序坞"选项
  $description:de-DE: Nur für die Auswahl "Dock" oben
  $description:es: Solo para la opción "Dock" de arriba
  $description:ru-RU: Только для варианта «Док» выше
  $description:ja-JP: 上の「Dock」の選択肢のみ
  $description:vi-VN: "Chỉ áp dụng khi chọn Dock ở mục Thanh tác vụ"
  $description:fr-FR: "Uniquement pour le choix \"Dock\" ci-dessus"
  $description:tr-TR: "Yalnızca yukarıdaki \"Dock\" seçeneği için"
  $description:ko-KR: "위의 \"Dock\" 선택에만 적용돼요"
  $description:id-ID: "Hanya untuk pilihan \"Dok\" di atas"
  $description:pl-PL: "Tylko dla opcji „Dock” powyżej"
  $description:th-TH: "เฉพาะตัวเลือก \"Dock\" ด้านบน"
  $description:zh-TW: "僅適用於上方的「Dock」選項"
- animations:
  - enabled: true
    $name: Animations
    $name:pt-BR: Animações
    $name:zh-CN: 动画
    $name:de-DE: Animationen
    $name:es: Animaciones
    $name:ru-RU: Анимации
    $name:ja-JP: アニメーション
    $name:vi-VN: "Bật hiệu ứng chuyển động"
    $name:fr-FR: "Animations"
    $name:tr-TR: "Animasyonlar"
    $name:ko-KR: "애니메이션"
    $name:id-ID: "Animasi"
    $name:pl-PL: "Animacje"
    $name:th-TH: "แอนิเมชัน"
    $name:zh-TW: "動畫"
    $description: The dock's and the transparent taskbar's animations (sliding, magnifying, bouncing). Off, everything changes at once
    $description:pt-BR: As animações da dock e da barra transparente (deslizar, ampliar, pular). Desligadas, tudo muda na hora
    $description:zh-CN: 程序坞和透明任务栏的动画（滑动、放大、弹跳）。关闭后，一切立即变化
    $description:de-DE: Die Animationen des Docks und der transparenten Taskleiste (Gleiten, Vergrößern, Hüpfen). Aus, ändert sich alles auf einmal
    $description:es: Las animaciones del dock y de la barra de tareas transparente (deslizar, ampliar, rebotar). Desactivadas, todo cambia de golpe
    $description:ru-RU: Анимации дока и прозрачной панели задач (выезд, увеличение, подпрыгивание). Если выключено, всё меняется мгновенно
    $description:ja-JP: Dock と透明タスクバーのアニメーション（スライド、拡大、バウンス）。オフにすると、すべてが即座に切り替わります
    $description:vi-VN: "Bật hiệu ứng trượt, phóng đại và nảy biểu tượng cho Dock và thanh tác vụ trong suốt. Khi tắt, các thay đổi diễn ra ngay, không có chuyển động trung gian"
    $description:fr-FR: "Les animations du dock et de la barre des tâches transparente (glissement, agrandissement, rebonds). Désactivé, tout change d'un coup"
    $description:tr-TR: "Dock'un ve saydam görev çubuğunun animasyonları (kayma, büyütme, zıplama). Kapalıyken her şey bir anda değişir"
    $description:ko-KR: "Dock과 투명 작업 표시줄의 애니메이션(슬라이드, 확대, 튀어 오르기)이에요. 끄면 모든 것이 한 번에 바뀌어요"
    $description:id-ID: "Animasi dok dan bilah tugas transparan (meluncur, membesar, memantul). Jika nonaktif, semuanya berubah seketika"
    $description:pl-PL: "Animacje docka i przezroczystego paska zadań (wysuwanie, powiększanie, podskoki). Wyłączone: wszystko zmienia się od razu"
    $description:th-TH: "แอนิเมชันของ Dock และทาสก์บาร์แบบโปร่งใส (เลื่อน ขยาย เด้ง) หากปิด ทุกอย่างจะเปลี่ยนทันที"
    $description:zh-TW: "Dock 和透明工作列的動畫（滑動、放大、跳動）。關閉後，一切會立即變化"
  - level: all
    $name: How many
    $name:pt-BR: Quantas
    $name:zh-CN: 数量
    $name:de-DE: Wie viele
    $name:es: Cuántas
    $name:ru-RU: Сколько
    $name:ja-JP: 量
    $name:vi-VN: "Mức độ hiệu ứng"
    $name:fr-FR: "Combien"
    $name:tr-TR: "Kaç tane"
    $name:ko-KR: "정도"
    $name:id-ID: "Seberapa banyak"
    $name:pl-PL: "Ile"
    $name:th-TH: "จำนวนเท่าใด"
    $name:zh-TW: "數量"
    $description: '"Partial" keeps the taskbar sliding in and out, and drops what only decorates, for slower computers'
    $description:pt-BR: '"Parciais" mantém a barra entrando e saindo, e tira o que só enfeita, para computadores mais lentos'
    $description:zh-CN: '"部分"保留任务栏滑入和滑出的动画，去掉只用于装饰的动画，适合较慢的电脑'
    $description:de-DE: '"Teilweise" lässt die Taskleiste weiter ein- und ausgleiten und lässt weg, was nur dekoriert, für langsamere Computer'
    $description:es: '"Parcial" mantiene el deslizamiento de la barra de tareas y quita lo que solo decora, para equipos más lentos'
    $description:ru-RU: '«Частично» оставляет выезд и уход панели задач и убирает то, что только украшает, для медленных компьютеров'
    $description:ja-JP: '「一部」はタスクバーのスライドイン/アウトを残し、装飾だけのものを省きます。低速な PC 向けです'
    $description:vi-VN: "Chế độ Cơ bản giữ hiệu ứng trượt ẩn/hiện và bỏ bớt hiệu ứng trang trí để giảm tải cho máy cấu hình thấp"
    $description:fr-FR: "\"Partiel\" garde le glissement de la barre des tâches à l'entrée et à la sortie, et supprime ce qui ne fait que décorer, pour les ordinateurs plus lents"
    $description:tr-TR: "\"Kısmi\" görev çubuğunun içeri ve dışarı kaymasını korur, yalnızca süsleyenleri çıkarır; yavaş bilgisayarlar için"
    $description:ko-KR: "\"일부\"는 작업 표시줄의 슬라이드는 유지하고 장식용 효과만 줄여요. 느린 컴퓨터에 알맞아요"
    $description:id-ID: "\"Sebagian\" mempertahankan bilah tugas yang meluncur masuk dan keluar, dan menghilangkan yang hanya hiasan, untuk komputer yang lebih lambat"
    $description:pl-PL: "„Częściowe” zachowują wysuwanie i chowanie paska zadań, a pomijają to, co tylko zdobi, dla wolniejszych komputerów"
    $description:th-TH: "\"บางส่วน\" ยังคงการเลื่อนเข้าออกของทาสก์บาร์ และตัดสิ่งที่เป็นแค่การตกแต่ง สำหรับคอมพิวเตอร์ที่ช้ากว่า"
    $description:zh-TW: "「部分」保留工作列滑入和滑出的動畫，去掉只用於裝飾的動畫，適合較慢的電腦"
    $options:
    - all: All
    - partial: "Partial: no bounces, glows, color blends, counting numbers nor scrolling text"
    - none: None
    $options:pt-BR:
    - all: Todas
    - partial: "Parciais: sem quiques, brilhos, mistura de cores, números contando nem texto rolando"
    - none: Nenhuma
    $options:zh-CN:
    - all: 全部
    - partial: "部分：没有弹跳、发光、颜色渐变、数字滚动和文字滚动"
    - none: 无
    $options:de-DE:
    - all: Alle
    - partial: "Teilweise: kein Hüpfen, Leuchten, Farbübergänge, Zählzahlen oder Lauftext"
    - none: Keine
    $options:es:
    - all: Todas
    - partial: "Parcial: sin rebotes, brillos, mezclas de color, números que cuentan ni texto que se desplaza"
    - none: Ninguna
    $options:ru-RU:
    - all: Все
    - partial: "Частично: без подпрыгиваний, свечения, смешения цветов, счёта чисел и прокрутки текста"
    - none: Нет
    $options:ja-JP:
    - all: すべて
    - partial: "一部: バウンス、グロー、色のブレンド、数字のカウント、テキストのスクロールなし"
    - none: なし
    $options:vi-VN:
    - all: "Đầy đủ"
    - partial: "Cơ bản: tắt hiệu ứng nảy, phát sáng, chuyển màu, đổi số và cuộn chữ"
    - none: "Tắt hiệu ứng"
    $options:fr-FR:
    - all: "Tout"
    - partial: "Partiel : ni rebonds, ni lueurs, ni fondus de couleur, ni nombres qui défilent, ni texte qui défile"
    - none: "Aucun"
    $options:tr-TR:
    - all: "Tümü"
    - partial: "Kısmi: zıplama, parıltı, renk geçişi, sayıların sayılması ve kayan metin yok"
    - none: "Yok"
    $options:ko-KR:
    - all: "전체"
    - partial: "일부: 튀어 오르기, 빛, 색 혼합, 숫자 카운트, 스크롤 텍스트 없음"
    - none: "없음"
    $options:id-ID:
    - all: "Semua"
    - partial: "Sebagian: tanpa pantulan, cahaya, perpaduan warna, angka berhitung, atau teks bergulir"
    - none: "Tidak ada"
    $options:pl-PL:
    - all: "Wszystkie"
    - partial: "Częściowe: bez podskoków, poświaty, przejść kolorów, liczących liczb i przewijanego tekstu"
    - none: "Brak"
    $options:th-TH:
    - all: "ทั้งหมด"
    - partial: "บางส่วน: ไม่มีการเด้ง แสงเรือง การผสมสี ตัวเลขนับ หรือข้อความเลื่อน"
    - none: "ไม่มี"
    $options:zh-TW:
    - all: "全部"
    - partial: "部分：沒有跳動、光暈、顏色漸變、數字滾動和文字捲動"
    - none: "無"
  - speed: 125
    $name: Speed (%)
    $name:pt-BR: Velocidade (%)
    $name:zh-CN: 速度（%）
    $name:de-DE: Geschwindigkeit (%)
    $name:es: Velocidad (%)
    $name:ru-RU: Скорость (%)
    $name:ja-JP: 速度 (%)
    $name:vi-VN: "Tốc độ hiệu ứng (%)"
    $name:fr-FR: "Vitesse (%)"
    $name:tr-TR: "Hız (%)"
    $name:ko-KR: "속도 (%)"
    $name:id-ID: "Kecepatan (%)"
    $name:pl-PL: "Szybkość (%)"
    $name:th-TH: "ความเร็ว (%)"
    $name:zh-TW: "速度（%）"
    $description: More is faster, less is slower (50-200, default 125)
    $description:pt-BR: Mais é mais rápido, menos é mais lento (50-200, padrão 125)
    $description:zh-CN: 越大越快，越小越慢（50-200，默认 125）
    $description:de-DE: Mehr ist schneller, weniger langsamer (50-200, Standard 125)
    $description:es: Más es más rápido, menos más lento (50-200, predeterminado 125)
    $description:ru-RU: Больше — быстрее, меньше — медленнее (50-200, по умолчанию 125)
    $description:ja-JP: 大きいほど速く、小さいほど遅くなります（50-200、既定値 125）
    $description:vi-VN: "Giá trị càng cao, hiệu ứng càng nhanh (50–200, mặc định 125)"
    $description:fr-FR: "Plus, c'est plus rapide ; moins, c'est plus lent (50-200, par défaut 125)"
    $description:tr-TR: "Daha fazlası daha hızlı, daha azı daha yavaştır (50-200, varsayılan 125)"
    $description:ko-KR: "높을수록 빠르고 낮을수록 느려요 (50–200, 기본값 125)"
    $description:id-ID: "Lebih tinggi lebih cepat, lebih rendah lebih lambat (50-200, default 125)"
    $description:pl-PL: "Więcej to szybciej, mniej to wolniej (50-200, domyślnie 125)"
    $description:th-TH: "มากขึ้นคือเร็วขึ้น น้อยลงคือช้าลง (50-200 ค่าเริ่มต้น 125)"
    $description:zh-TW: "越大越快，越小越慢（50-200，預設 125）"
  - frameRate: screen
    $name: Frame rate limit
    $name:pt-BR: Limite de quadros por segundo
    $name:zh-CN: 帧率限制
    $name:de-DE: Bildratenlimit
    $name:es: Límite de fotogramas
    $name:ru-RU: Ограничение частоты кадров
    $name:ja-JP: フレーム レートの上限
    $name:vi-VN: "Giới hạn tốc độ khung hình (FPS)"
    $name:fr-FR: "Limite d'images par seconde"
    $name:tr-TR: "Kare hızı sınırı"
    $name:ko-KR: "프레임 속도 제한"
    $name:id-ID: "Batas frame rate"
    $name:pl-PL: "Limit klatek na sekundę"
    $name:th-TH: "จำกัดอัตราเฟรม"
    $name:zh-TW: "影格速率限制"
    $description: Fewer frames cost less on slower computers; the animations keep their length
    $description:pt-BR: Menos quadros custam menos em computadores mais lentos; as animações mantêm a duração
    $description:zh-CN: 较少的帧在较慢的电脑上开销更小；动画时长不变
    $description:de-DE: Weniger Bilder kosten auf langsameren Computern weniger; die Animationen behalten ihre Dauer
    $description:es: Menos fotogramas cuestan menos en equipos más lentos; las animaciones mantienen su duración
    $description:ru-RU: Меньше кадров — меньше нагрузка на медленных компьютерах; длительность анимаций сохраняется
    $description:ja-JP: フレーム数が少ないほど低速な PC での負荷が下がります。アニメーションの長さは変わりません
    $description:vi-VN: "Giảm tốc độ khung hình để giảm tải cho máy cấu hình thấp. Thời lượng của hiệu ứng vẫn giữ nguyên"
    $description:fr-FR: "Moins d'images coûtent moins sur les ordinateurs plus lents ; les animations gardent leur durée"
    $description:tr-TR: "Daha az kare yavaş bilgisayarlarda daha az yük bindirir; animasyonların süresi aynı kalır"
    $description:ko-KR: "프레임이 적을수록 느린 컴퓨터에서 부담이 줄어요. 애니메이션 길이는 그대로예요"
    $description:id-ID: "Lebih sedikit frame lebih ringan untuk komputer lambat; durasi animasi tetap sama"
    $description:pl-PL: "Mniej klatek mniej obciąża wolniejsze komputery; animacje zachowują swoją długość"
    $description:th-TH: "เฟรมน้อยลงช่วยให้คอมพิวเตอร์ที่ช้าทำงานเบาลง แอนิเมชันยังยาวเท่าเดิม"
    $description:zh-TW: "較少的影格在較慢的電腦上負擔較小；動畫時長不變"
    $options:
    - screen: The screen's rate
    - fps90: About 90 a second
    - fps60: About 60 a second
    - fps30: About 30 a second
    $options:pt-BR:
    - screen: A taxa da tela
    - fps90: Cerca de 90 por segundo
    - fps60: Cerca de 60 por segundo
    - fps30: Cerca de 30 por segundo
    $options:zh-CN:
    - screen: 屏幕刷新率
    - fps90: 约每秒 90 帧
    - fps60: 约每秒 60 帧
    - fps30: 约每秒 30 帧
    $options:de-DE:
    - screen: Die Rate des Bildschirms
    - fps90: Etwa 90 pro Sekunde
    - fps60: Etwa 60 pro Sekunde
    - fps30: Etwa 30 pro Sekunde
    $options:es:
    - screen: La tasa de la pantalla
    - fps90: Unos 90 por segundo
    - fps60: Unos 60 por segundo
    - fps30: Unos 30 por segundo
    $options:ru-RU:
    - screen: Частота экрана
    - fps90: Около 90 в секунду
    - fps60: Около 60 в секунду
    - fps30: Около 30 в секунду
    $options:ja-JP:
    - screen: 画面のリフレッシュ レート
    - fps90: 約 90 フレーム/秒
    - fps60: 約 60 フレーム/秒
    - fps30: 約 30 フレーム/秒
    $options:vi-VN:
    - screen: "Theo tần số quét màn hình"
    - fps90: "Khoảng 90 FPS"
    - fps60: "Khoảng 60 FPS"
    - fps30: "Khoảng 30 FPS"
    $options:fr-FR:
    - screen: "La fréquence de l'écran"
    - fps90: "Environ 90 par seconde"
    - fps60: "Environ 60 par seconde"
    - fps30: "Environ 30 par seconde"
    $options:tr-TR:
    - screen: "Ekranın hızı"
    - fps90: "Saniyede yaklaşık 90"
    - fps60: "Saniyede yaklaşık 60"
    - fps30: "Saniyede yaklaşık 30"
    $options:ko-KR:
    - screen: "화면의 주사율"
    - fps90: "초당 약 90프레임"
    - fps60: "초당 약 60프레임"
    - fps30: "초당 약 30프레임"
    $options:id-ID:
    - screen: "Laju layar"
    - fps90: "Sekitar 90 per detik"
    - fps60: "Sekitar 60 per detik"
    - fps30: "Sekitar 30 per detik"
    $options:pl-PL:
    - screen: "Odświeżanie ekranu"
    - fps90: "Około 90 na sekundę"
    - fps60: "Około 60 na sekundę"
    - fps30: "Około 30 na sekundę"
    $options:th-TH:
    - screen: "ตามอัตรารีเฟรชของหน้าจอ"
    - fps90: "ประมาณ 90 ต่อวินาที"
    - fps60: "ประมาณ 60 ต่อวินาที"
    - fps30: "ประมาณ 30 ต่อวินาที"
    $options:zh-TW:
    - screen: "螢幕更新率"
    - fps90: "約每秒 90 格"
    - fps60: "約每秒 60 格"
    - fps30: "約每秒 30 格"
  $name: Dock animations
  $name:pt-BR: Animações da dock
  $name:zh-CN: 程序坞动画
  $name:de-DE: Dock-Animationen
  $name:es: Animaciones del dock
  $name:ru-RU: Анимации дока
  $name:ja-JP: Dock のアニメーション
  $name:vi-VN: "Hiệu ứng chuyển động của Dock"
  $name:fr-FR: "Animations du dock"
  $name:tr-TR: "Dock animasyonları"
  $name:ko-KR: "Dock 애니메이션"
  $name:id-ID: "Animasi dok"
  $name:pl-PL: "Animacje docka"
  $name:th-TH: "แอนิเมชันของ Dock"
  $name:zh-TW: "Dock 動畫"
  $description: For the dock and the transparent taskbar. The island's own animations are in its settings (they start as these were)
  $description:pt-BR: Para a dock e a barra transparente. As animações da ilha ficam nas configurações dela (começam como estas estavam)
  $description:zh-CN: 适用于程序坞和透明任务栏。灵动岛自己的动画在它的设置中（初始与这里相同）
  $description:de-DE: Für das Dock und die transparente Taskleiste. Die eigenen Animationen der Insel stehen in ihren Einstellungen (sie starten wie diese)
  $description:es: Para el dock y la barra de tareas transparente. Las animaciones propias de la isla están en su configuración (empiezan como estas)
  $description:ru-RU: Для дока и прозрачной панели задач. Анимации острова — в его настройках (они начинаются такими же)
  $description:ja-JP: Dock と透明タスクバー用です。アイランドのアニメーションはその設定にあります（初期値はこれらと同じ）
  $description:vi-VN: "Áp dụng cho Dock và thanh tác vụ trong suốt. Hiệu ứng của Island được chỉnh trong cài đặt Island; giá trị ban đầu được lấy từ các thiết lập này"
  $description:fr-FR: "Pour le dock et la barre des tâches transparente. Les animations propres à l'île sont dans ses paramètres (elles démarrent comme celles-ci)"
  $description:tr-TR: "Dock ve saydam görev çubuğu için. Adanın kendi animasyonları ayarlarındadır (bunlar gibi başlarlar)"
  $description:ko-KR: "Dock과 투명 작업 표시줄용이에요. 아일랜드 자체의 애니메이션은 아일랜드 설정에 있어요(처음에는 이 설정과 같아요)"
  $description:id-ID: "Untuk dok dan bilah tugas transparan. Animasi pulau sendiri ada di pengaturannya (awalnya mengikuti pengaturan ini)"
  $description:pl-PL: "Dla docka i przezroczystego paska zadań. Animacje samej wyspy są w jej ustawieniach (na początku są takie jak te)"
  $description:th-TH: "สำหรับ Dock และทาสก์บาร์แบบโปร่งใส แอนิเมชันของเกาะเองอยู่ในการตั้งค่าของเกาะ (เริ่มต้นตามค่าเหล่านี้)"
  $description:zh-TW: "適用於 Dock 和透明工作列。動態島自己的動畫在它的設定中（一開始與這裡相同）"
*/
// ==/WindhawkModSettings==
