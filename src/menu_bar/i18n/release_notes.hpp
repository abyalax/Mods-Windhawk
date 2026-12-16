#pragma once
// What the last two published versions brought (the settings' "What's new",
// newest first): a short summary for users, in each of the island's
// languages, in TextLanguage's order. A line starting with "#" is a heading,
// the others are items; an item can start with the option it tells about in
// braces (see ControlPanel::NoteTarget). The earlier versions' notes are on
// the mod's site (kEarlierVersions): on each release the oldest one here
// moves there.
struct ReleaseNotes {
    PCWSTR version;
    PCWSTR text[kTextLanguages];
};
const ReleaseNotes kReleaseNotes[] = {
    {L"3.4.1",
     {
         L"#Improvements\n"
         L"Windhawk needs about 60 MB less memory to install and update the mod.\n"
         L"The calendar shows all of your own events of a day, the list scrolling (4 before).\n"
         L"{AiPillLimit}AI usage: choose which of Claude Code's and Codex's limits the pill shows (the closest to its limit, the 5-hour session, the week or both) and what each shows.\n"
         L"{PetLineShift}Faísca on the hidden island: a slider moves her away from the screen's edge, so she and her glow fit on the screen (Faísca section).\n"
         L"#Fixes\n"
         L"A full review of the mod fixed small problems in alarms, song lyrics, the weather, updates, online calendars, notes and folders on two monitors, backups and the dock.\n"
         L"The island no longer freezes when a network folder stops answering or when you copy something very large (like many cells in Excel).\n"
         L"Dock: turning off the dots under open apps works again (the transparent taskbar has none).\n"
         L"An emoji in the island's text boxes is erased and stepped over as one character.\n"
         L"A middle click on the bell turns Do not disturb on or off on every island at once.\n"
         L"What's playing shows the icon and the volume slider of apps that give Windows an ID of their own, like Eclipse or Telegram.\n"
         L"The bar's inner corners option is dimmed, with the reason, when the Liquid Glass or an always see-through bar is on, since neither shows them.\n"
         L"On Windows' new taskbar, where the dock doesn't work yet, the island now says so once instead of the dock just not showing up.\n"
         L"An app's number on the island no longer counts the notifications you already cleared or dismissed on the island.\n"
         L"Explorer no longer crashes when you switch virtual desktops right as the taskbar shows or hides.\n"
         L"“Windows taskbar, only the apps” with the island off keeps the taskbar's clock and tray icons.\n"
         L"Clicking an app's tray icon on the island no longer moves the app's own window under the island, and in the tray grid its menu opens downward.\n"
         L"Two tray icons from the same program, like two AutoHotkey scripts, are no longer mixed up on the island: each opens its own menu.\n"
         L"Notifications from apps like Unigram no longer show “<![CDATA[” in their text.\n"
         L"Clicking a notification from an app that isn't in the Start menu opens the island's list instead of a Windows error.",
         L"#Melhorias\n"
         L"O Windhawk precisa de uns 60 MB a menos de memória para instalar e atualizar o mod.\n"
         L"O calendário mostra todos os seus eventos do dia, com a lista rolando (antes eram 4).\n"
         L"{AiPillLimit}Uso de IA: escolha quais limites do Claude Code e do Codex a pílula mostra (o mais perto do limite, a sessão de 5 horas, a semana ou os dois) e o que cada um mostra.\n"
         L"{PetLineShift}Faísca na ilha escondida: um controle afasta ela da borda da tela, para ela e o brilho caberem na tela (seção Faísca).\n"
         L"#Correções\n"
         L"Uma revisão completa do mod corrigiu pequenos problemas em alarmes, letras de música, clima, atualizações, agendas online, notas e pastas com dois monitores, backups e a dock.\n"
         L"A ilha não trava mais quando uma pasta de rede para de responder ou quando você copia algo muito grande (como muitas células no Excel).\n"
         L"Dock: desligar os pontos sob os apps abertos volta a funcionar (a barra transparente fica sem eles).\n"
         L"Um emoji nas caixas de texto da ilha é apagado e percorrido como um caractere só.\n"
         L"O clique do meio no sino liga ou desliga o Não incomodar em todas as ilhas de uma vez.\n"
         L"O que está tocando mostra o ícone e o controle de volume de apps que dão ao Windows um ID próprio, como o Eclipse e o Telegram.\n"
         L"A opção Cantos de dentro da barra fica apagada, com o motivo, quando o Liquid Glass ou a barra sempre transparente está ligado, já que nenhum dos dois mostra os cantos.\n"
         L"Na barra de tarefas nova do Windows, onde a dock ainda não funciona, a ilha agora avisa uma vez, em vez de a dock simplesmente não aparecer.\n"
         L"O número de um app na ilha não conta mais as notificações que você já limpou ou dispensou na ilha.\n"
         L"O Explorer não fecha mais quando você troca de área de trabalho virtual bem na hora em que a barra de tarefas aparece ou some.\n"
         L"“Barra do Windows só com os apps” com a ilha desligada mantém o relógio e os ícones da bandeja na barra.\n"
         L"Clicar no ícone da bandeja de um app na ilha não move mais a janela do próprio app para baixo da ilha, e na grade da bandeja o menu dele abre para baixo.\n"
         L"Dois ícones da bandeja do mesmo programa, como dois scripts do AutoHotkey, não se confundem mais na ilha: cada um abre o próprio menu.\n"
         L"Notificações de apps como o Unigram não mostram mais “<![CDATA[” no texto.\n"
         L"Clicar numa notificação de um app que não está no menu Iniciar abre a lista da ilha em vez de um erro do Windows.",
         L"#改进\n"
         L"Windhawk 安装和更新此模组时所需的内存减少约 60 MB。\n"
         L"日历显示你自己当天的所有事件，列表可滚动（之前为 4 个）。\n"
         L"{AiPillLimit}AI 用量：可选择胶囊上显示 Claude Code 和 Codex 的哪个限额（最接近上限的、5 小时会话、本周或两者）以及每个限额显示什么。\n"
         L"{PetLineShift}隐藏灵动岛上的 Faísca：新增滑块，可让她离屏幕边缘远一些，让她和光晕都留在屏幕上（Faísca 部分）。\n"
         L"#修复\n"
         L"对模组的全面检查修复了闹钟、歌词、天气、更新、在线日历、双显示器下的笔记和文件夹、备份以及程序坞中的小问题。\n"
         L"当网络文件夹停止响应，或复制非常大的内容（例如 Excel 中的大量单元格）时，灵动岛不再卡住。\n"
         L"程序坞：关闭已打开应用下方的圆点重新生效（透明任务栏没有圆点）。\n"
         L"灵动岛文本框中的表情符号现在作为一个字符删除，光标也一次跨过。\n"
         L"用鼠标中键点击铃铛，可同时在所有灵动岛上开启或关闭勿扰。\n"
         L"“正在播放”现在会显示向 Windows 提供自有 ID 的应用（如 Eclipse 或 Telegram）的图标和音量滑块。\n"
         L"开启 Liquid Glass 或始终透明的栏时，“栏的内侧圆角”会变灰并显示原因，因为两者都不显示内侧圆角。\n"
         L"在 Windows 新版任务栏上（程序坞暂不支持），灵动岛现在会提示一次，而不是让程序坞直接不出现。\n"
         L"灵动岛上应用的数字不再计入你已在灵动岛上清除或关闭的通知。\n"
         L"在任务栏显示或隐藏的同时切换虚拟桌面时，资源管理器不再崩溃。\n"
         L"关闭灵动岛时，“Windows 任务栏，只显示应用”会保留任务栏的时钟和托盘图标。\n"
         L"在灵动岛上点击应用的托盘图标不再把应用自己的窗口移到灵动岛下方；在托盘网格中，它的菜单会向下打开。\n"
         L"同一程序的两个托盘图标（例如两个 AutoHotkey 脚本）在灵动岛上不再混淆：每个都会打开自己的菜单。\n"
         L"来自 Unigram 等应用的通知不再在文字中显示“<![CDATA[”。\n"
         L"点击不在开始菜单中的应用的通知时，会打开灵动岛的列表，而不是 Windows 错误。",
         L"#Verbesserungen\n"
         L"Windhawk braucht etwa 60 MB weniger Arbeitsspeicher, um die Mod zu installieren und zu aktualisieren.\n"
         L"Der Kalender zeigt alle eigenen Termine eines Tages, die Liste scrollt (vorher 4).\n"
         L"{AiPillLimit}KI-Nutzung: Wähle, welche Limits von Claude Code und Codex die Kapsel zeigt (das, was am nächsten am Limit ist, die 5-Stunden-Sitzung, die Woche oder beide) und was jedes zeigt.\n"
         L"{PetLineShift}Faísca auf der versteckten Insel: ein Regler rückt sie vom Bildschirmrand weg, damit sie und ihr Leuchten auf den Bildschirm passen (Bereich Faísca).\n"
         L"#Korrekturen\n"
         L"Eine vollständige Prüfung der Mod hat kleine Fehler bei Weckern, Songtexten, Wetter, Updates, Online-Kalendern, Notizen und Ordnern mit zwei Monitoren, Sicherungen und dem Dock behoben.\n"
         L"Die Insel friert nicht mehr ein, wenn ein Netzwerkordner nicht mehr antwortet oder wenn du etwas sehr Großes kopierst (etwa viele Zellen in Excel).\n"
         L"Dock: Das Ausschalten der Punkte unter geöffneten Apps wirkt wieder (die transparente Taskleiste hat keine).\n"
         L"Ein Emoji in den Textfeldern der Insel wird als ein Zeichen gelöscht und übersprungen.\n"
         L"Ein Mittelklick auf die Glocke schaltet Nicht stören auf allen Inseln zugleich ein oder aus.\n"
         L"Wiedergabe zeigt das Symbol und den Lautstärkeregler von Apps, die Windows eine eigene ID geben, etwa Eclipse oder Telegram.\n"
         L"„Innere Ecken der Leiste“ ist ausgegraut, mit dem Grund, wenn Liquid Glass oder eine immer durchsichtige Leiste an ist, denn beide zeigen sie nicht.\n"
         L"Auf der neuen Taskleiste von Windows, auf der das Dock noch nicht funktioniert, sagt die Insel das jetzt einmal, statt dass das Dock einfach fehlt.\n"
         L"Die Zahl einer App auf der Insel zählt keine Benachrichtigungen mehr, die du auf der Insel schon gelöscht oder weggewischt hast.\n"
         L"Der Explorer stürzt nicht mehr ab, wenn du den virtuellen Desktop genau dann wechselst, wenn die Taskleiste erscheint oder verschwindet.\n"
         L"„Windows-Taskleiste, nur die Apps“ behält bei ausgeschalteter Insel die Uhr und die Infobereichssymbole der Taskleiste.\n"
         L"Ein Klick auf das Infobereichssymbol einer App auf der Insel verschiebt das eigene Fenster der App nicht mehr unter die Insel, und im Raster öffnet sich ihr Menü nach unten.\n"
         L"Zwei Infobereichssymbole desselben Programms, etwa zwei AutoHotkey-Skripte, werden auf der Insel nicht mehr verwechselt: Jedes öffnet sein eigenes Menü.\n"
         L"Benachrichtigungen von Apps wie Unigram zeigen kein „<![CDATA[“ mehr im Text.\n"
         L"Ein Klick auf die Benachrichtigung einer App, die nicht im Startmenü steht, öffnet die Liste der Insel statt eines Windows-Fehlers.",
         L"#Mejoras\n"
         L"Windhawk necesita unos 60 MB menos de memoria para instalar y actualizar el mod.\n"
         L"El calendario muestra todos tus eventos del día, con la lista desplazándose (antes eran 4).\n"
         L"{AiPillLimit}Uso de IA: elige qué límites de Claude Code y Codex muestra la píldora (el más cerca de su límite, la sesión de 5 horas, la semana o los dos) y qué muestra cada uno.\n"
         L"{PetLineShift}Faísca en la isla oculta: un control la aleja del borde de la pantalla, para que ella y su brillo quepan en la pantalla (sección Faísca).\n"
         L"#Correcciones\n"
         L"Una revisión completa del mod corrigió pequeños problemas en alarmas, letras de canciones, el tiempo, actualizaciones, calendarios en línea, notas y carpetas con dos monitores, copias de seguridad y el dock.\n"
         L"La isla ya no se congela cuando una carpeta de red deja de responder o cuando copias algo muy grande (como muchas celdas en Excel).\n"
         L"Dock: desactivar los puntos bajo las apps abiertas vuelve a funcionar (la barra de tareas transparente no los tiene).\n"
         L"Un emoji en los cuadros de texto de la isla se borra y se recorre como un solo carácter.\n"
         L"Un clic central en la campana activa o desactiva No molestar en todas las islas a la vez.\n"
         L"Reproduciendo muestra el icono y el control de volumen de las apps que le dan a Windows un ID propio, como Eclipse o Telegram.\n"
         L"«Esquinas interiores de la barra» aparece atenuada, con el motivo, cuando el Liquid Glass o una barra siempre transparente está activo, ya que ninguno las muestra.\n"
         L"En la nueva barra de tareas de Windows, donde el dock aún no funciona, la isla ahora lo avisa una vez en lugar de que el dock simplemente no aparezca.\n"
         L"El número de una app en la isla ya no cuenta las notificaciones que ya borraste o descartaste en la isla.\n"
         L"El Explorador ya no se cierra al cambiar de escritorio virtual justo cuando la barra de tareas aparece o se oculta.\n"
         L"“Barra de tareas de Windows, solo las apps” con la isla apagada mantiene el reloj y los iconos de la bandeja en la barra.\n"
         L"Hacer clic en el icono de bandeja de una app en la isla ya no mueve la ventana de la propia app debajo de la isla, y en la cuadrícula de la bandeja su menú se abre hacia abajo.\n"
         L"Dos iconos de bandeja del mismo programa, como dos scripts de AutoHotkey, ya no se confunden en la isla: cada uno abre su propio menú.\n"
         L"Las notificaciones de apps como Unigram ya no muestran “<![CDATA[” en su texto.\n"
         L"Hacer clic en la notificación de una app que no está en el menú Inicio abre la lista de la isla en lugar de un error de Windows.",
         L"#Улучшения\n"
         L"Windhawk нужно примерно на 60 МБ меньше памяти, чтобы установить и обновить мод.\n"
         L"Календарь показывает все ваши события за день, список прокручивается (раньше было 4).\n"
         L"{AiPillLimit}Использование ИИ: выберите, какие лимиты Claude Code и Codex показывает капсула (ближайший к пределу, 5-часовую сессию, неделю или оба) и что показывает каждый.\n"
         L"{PetLineShift}Faísca на скрытом острове: ползунок отодвигает её от края экрана, чтобы она и её свечение помещались на экране (раздел Faísca).\n"
         L"#Исправления\n"
         L"Полная проверка мода исправила мелкие ошибки в будильниках, текстах песен, погоде, обновлениях, онлайн-календарях, заметках и папках на двух мониторах, резервных копиях и доке.\n"
         L"Остров больше не зависает, когда сетевая папка перестаёт отвечать или когда вы копируете что-то очень большое (например, много ячеек в Excel).\n"
         L"Док: отключение точек под открытыми приложениями снова работает (у прозрачной панели задач их нет).\n"
         L"Эмодзи в текстовых полях острова удаляется и пропускается курсором как один символ.\n"
         L"Щелчок средней кнопкой по колокольчику включает или выключает «Не беспокоить» сразу на всех островах.\n"
         L"«Сейчас играет» показывает значок и ползунок громкости приложений, которые задают Windows собственный ID, например Eclipse или Telegram.\n"
         L"«Внутренние углы панели» затемняется с указанием причины, когда включён Liquid Glass или всегда прозрачная панель: ни там, ни там они не видны.\n"
         L"На новой панели задач Windows, где док пока не работает, остров теперь один раз сообщает об этом, а не просто не показывает док.\n"
         L"Число у приложения на острове больше не учитывает уведомления, которые вы уже очистили или закрыли на острове.\n"
         L"Проводник больше не падает, если переключить виртуальный рабочий стол в тот момент, когда панель задач появляется или скрывается.\n"
         L"«Панель задач Windows, только приложения» при выключенном острове оставляет на панели часы и значки трея.\n"
         L"Щелчок по значку приложения в трее на острове больше не перемещает собственное окно приложения под остров, а в сетке трея его меню открывается вниз.\n"
         L"Два значка в трее от одной программы, например два скрипта AutoHotkey, больше не путаются на острове: каждый открывает своё меню.\n"
         L"Уведомления приложений вроде Unigram больше не показывают «<![CDATA[» в тексте.\n"
         L"Щелчок по уведомлению приложения, которого нет в меню «Пуск», открывает список острова вместо ошибки Windows.",
         L"#改善\n"
         L"Windhawk が Mod をインストール・更新するときに必要なメモリが約 60 MB 減りました。\n"
         L"カレンダーにその日の自分の予定をすべて表示できます。リストはスクロールします（以前は 4 件）。\n"
         L"{AiPillLimit}AI の使用量：ピルに Claude Code と Codex のどの上限を出すか（上限にいちばん近いもの、5 時間のセッション、週、または両方）と、それぞれに何を出すかを選べます。\n"
         L"{PetLineShift}隠れたアイランドの Faísca：スライダーで彼女を画面の端から離し、彼女と光が画面に収まるようにできます（Faísca セクション）。\n"
         L"#修正\n"
         L"Mod 全体の見直しで、アラーム、歌詞、天気、更新、オンラインカレンダー、2 台のモニターでのメモとフォルダー、バックアップ、Dock の小さな問題を修正しました。\n"
         L"ネットワークフォルダーが応答しなくなったときや、とても大きなもの（Excel の大量のセルなど）をコピーしたときに、アイランドが固まらなくなりました。\n"
         L"Dock：開いているアプリの下のドットをオフにする設定が再び効くようになりました（透明なタスクバーにはドットがありません）。\n"
         L"アイランドのテキストボックスで、絵文字が 1 文字として削除・移動されるようになりました。\n"
         L"ベルを中クリックすると、すべてのアイランドの応答不可を一度にオン・オフできます。\n"
         L"「再生中」で、Windows に独自の ID を渡すアプリ（Eclipse や Telegram など）のアイコンと音量スライダーが表示されるようになりました。\n"
         L"Liquid Glass または常に透明なバーがオンのときは、どちらも内側の角を表示しないため、「バーの内側の角」が理由付きでグレー表示になります。\n"
         L"Dock がまだ動かない Windows の新しいタスクバーでは、Dock が表示されないままにせず、アイランドが一度お知らせするようになりました。\n"
         L"アイランドのアプリの数字に、アイランドで消去または閉じた通知が数えられなくなりました。\n"
         L"タスクバーが表示・非表示になる瞬間に仮想デスクトップを切り替えても、エクスプローラーが落ちなくなりました。\n"
         L"アイランドがオフのとき、「Windows タスクバー、アプリのみ」でもタスクバーの時計とトレイアイコンが残るようになりました。\n"
         L"アイランドでアプリのトレイアイコンをクリックしても、アプリ自身のウィンドウがアイランドの下に移動しなくなりました。トレイのグリッドではメニューが下向きに開きます。\n"
         L"同じプログラムの 2 つのトレイアイコン（AutoHotkey の 2 つのスクリプトなど）がアイランドで混同されなくなりました。それぞれ自分のメニューを開きます。\n"
         L"Unigram などのアプリの通知の文字に「<![CDATA[」が表示されなくなりました。\n"
         L"スタートメニューにないアプリの通知をクリックすると、Windows のエラーではなくアイランドの一覧が開くようになりました。",
         L"#Cải tiến\n"
         L"Windhawk cần ít hơn khoảng 60 MB bộ nhớ để cài đặt và cập nhật mod.\n"
         L"Lịch hiển thị tất cả sự kiện của bạn trong ngày, danh sách cuộn được (trước đây là 4).\n"
         L"{AiPillLimit}Mức sử dụng AI: chọn viên hiển thị giới hạn nào của Claude Code và Codex (cái gần giới hạn nhất, phiên 5 giờ, tuần hoặc cả hai) và mỗi giới hạn hiển thị gì.\n"
         L"{PetLineShift}Faísca khi Island bị ẩn: thanh trượt đưa cô ấy ra xa mép màn hình, để cô ấy và quầng sáng nằm gọn trên màn hình (mục Faísca).\n"
         L"#Sửa lỗi\n"
         L"Một lần rà soát toàn bộ mod đã sửa các lỗi nhỏ ở báo thức, lời bài hát, thời tiết, cập nhật, lịch trực tuyến, ghi chú và thư mục khi dùng hai màn hình, bản sao lưu và Dock.\n"
         L"Đảo không còn bị đứng khi một thư mục mạng ngừng phản hồi hoặc khi bạn sao chép thứ gì đó rất lớn (như nhiều ô trong Excel).\n"
         L"Dock: tắt các chấm dưới ứng dụng đang mở đã hoạt động trở lại (thanh tác vụ trong suốt không có chấm).\n"
         L"Biểu tượng cảm xúc trong các ô văn bản của đảo được xóa và di chuyển qua như một ký tự.\n"
         L"Nhấp chuột giữa vào chuông sẽ bật hoặc tắt Không làm phiền trên mọi đảo cùng lúc.\n"
         L"Đang phát hiển thị biểu tượng và thanh âm lượng của các ứng dụng tự đặt ID riêng cho Windows, như Eclipse hoặc Telegram.\n"
         L"Góc trong của thanh bị làm mờ, kèm lý do, khi bật Liquid Glass hoặc thanh luôn trong suốt, vì cả hai đều không hiển thị góc này.\n"
         L"Trên thanh tác vụ mới của Windows, nơi Dock chưa hoạt động, đảo giờ thông báo một lần thay vì Dock chỉ đơn giản là không xuất hiện.\n"
         L"Con số của ứng dụng trên Island không còn đếm các thông báo bạn đã xóa hoặc bỏ qua trên Island.\n"
         L"Explorer không còn bị đóng khi bạn chuyển màn hình ảo đúng lúc thanh tác vụ hiện hoặc ẩn.\n"
         L"“Thanh tác vụ Windows chỉ hiện ứng dụng” khi tắt Island vẫn giữ đồng hồ và biểu tượng khay trên thanh tác vụ.\n"
         L"Nhấp vào biểu tượng khay của ứng dụng trên Island không còn chuyển cửa sổ chính của ứng dụng xuống dưới Island, và trong lưới khay menu của nó mở xuống dưới.\n"
         L"Hai biểu tượng khay của cùng một chương trình, như hai script AutoHotkey, không còn bị lẫn trên Island: mỗi biểu tượng mở menu riêng của nó.\n"
         L"Thông báo từ các ứng dụng như Unigram không còn hiện “<![CDATA[” trong nội dung.\n"
         L"Nhấp vào thông báo của ứng dụng không có trong menu Start sẽ mở danh sách của Island thay vì lỗi của Windows.",
         L"#Améliorations\n"
         L"Windhawk a besoin d'environ 60 Mo de mémoire en moins pour installer et mettre à jour le mod.\n"
         L"Le calendrier affiche tous vos événements de la journée, la liste défilant (4 auparavant).\n"
         L"{AiPillLimit}Utilisation de l'IA : choisissez quelles limites de Claude Code et de Codex la pilule affiche (la plus proche de sa limite, la session de 5 heures, la semaine ou les deux) et ce que chacune affiche.\n"
         L"{PetLineShift}Faísca sur l'île masquée : un curseur l'éloigne du bord de l'écran, pour qu'elle et sa lueur tiennent à l'écran (section Faísca).\n"
         L"#Corrections\n"
         L"Une revue complète du mod a corrigé de petits problèmes dans les alarmes, les paroles, la météo, les mises à jour, les calendriers en ligne, les notes et dossiers sur deux écrans, les sauvegardes et le dock.\n"
         L"L'île ne se fige plus quand un dossier réseau cesse de répondre ou quand vous copiez quelque chose de très volumineux (comme beaucoup de cellules dans Excel).\n"
         L"Dock : désactiver les points sous les apps ouvertes fonctionne de nouveau (la barre des tâches transparente n'en a pas).\n"
         L"Un emoji dans les zones de texte de l'île s'efface et se parcourt comme un seul caractère.\n"
         L"Un clic du milieu sur la cloche active ou désactive Ne pas déranger sur toutes les îles à la fois.\n"
         L"Lecture en cours affiche l'icône et le curseur de volume des apps qui donnent à Windows un ID qui leur est propre, comme Eclipse ou Telegram.\n"
         L"« Coins intérieurs de la barre » est grisé, avec la raison, quand le Liquid Glass ou une barre toujours transparente est activé, car aucun des deux ne les affiche.\n"
         L"Sur la nouvelle barre des tâches de Windows, où le dock ne fonctionne pas encore, l'île le signale désormais une fois au lieu que le dock n'apparaisse simplement pas.\n"
         L"Le nombre d'une app sur l'île ne compte plus les notifications que vous avez déjà effacées ou ignorées sur l'île.\n"
         L"L'Explorateur ne plante plus quand vous changez de bureau virtuel au moment où la barre des tâches apparaît ou se cache.\n"
         L"« Barre des tâches Windows, seulement les apps » avec l'île désactivée garde l'horloge et les icônes de la zone de notification.\n"
         L"Cliquer sur l'icône d'une app dans la zone de notification de l'île ne déplace plus la fenêtre de l'app sous l'île, et dans la grille son menu s'ouvre vers le bas.\n"
         L"Deux icônes de la zone de notification d'un même programme, comme deux scripts AutoHotkey, ne sont plus confondues sur l'île : chacune ouvre son propre menu.\n"
         L"Les notifications d'apps comme Unigram n'affichent plus « <![CDATA[ » dans leur texte.\n"
         L"Cliquer sur la notification d'une app absente du menu Démarrer ouvre la liste de l'île au lieu d'une erreur de Windows.",
         L"#İyileştirmeler\n"
         L"Windhawk, modu yüklemek ve güncellemek için yaklaşık 60 MB daha az bellek kullanıyor.\n"
         L"Takvim günün tüm etkinliklerini gösteriyor, liste kayıyor (önceden 4).\n"
         L"{AiPillLimit}Yapay zekâ kullanımı: kapsülün Claude Code ve Codex'in hangi sınırlarını göstereceğini (sınırına en yakın olan, 5 saatlik oturum, hafta veya ikisi) ve her birinin ne göstereceğini seçin.\n"
         L"{PetLineShift}Gizli adada Faísca: bir kaydırıcı onu ekranın kenarından uzaklaştırır; böylece o ve parıltısı ekrana sığar (Faísca bölümü).\n"
         L"#Düzeltmeler\n"
         L"Modun baştan sona gözden geçirilmesiyle alarmlar, şarkı sözleri, hava durumu, güncellemeler, çevrim içi takvimler, iki monitörde notlar ve klasörler, yedekler ve dock'taki küçük sorunlar düzeltildi.\n"
         L"Bir ağ klasörü yanıt vermeyi bıraktığında veya çok büyük bir şey kopyaladığında (Excel'de çok sayıda hücre gibi) ada artık donmuyor.\n"
         L"Dock: açık uygulamaların altındaki noktaları kapatmak yeniden çalışıyor (saydam görev çubuğunda nokta yok).\n"
         L"Adanın metin kutularındaki bir emoji tek karakter olarak siliniyor ve üzerinden tek adımda geçiliyor.\n"
         L"Zile orta tıklamak, tüm adalarda Rahatsız etmeyin'i aynı anda açar veya kapatır.\n"
         L"Şimdi çalan, Windows'a kendi kimliğini veren uygulamaların (Eclipse veya Telegram gibi) simgesini ve ses kaydırıcısını gösteriyor.\n"
         L"Liquid Glass veya her zaman saydam çubuk açıkken, ikisi de göstermediği için “Çubuğun iç köşeleri” gerekçesiyle soluk görünüyor.\n"
         L"Dock'un henüz çalışmadığı yeni Windows görev çubuğunda ada artık dock'un sadece görünmemesi yerine bunu bir kez bildiriyor.\n"
         L"Adadaki bir uygulamanın sayısı, adada zaten temizlediğiniz veya kapattığınız bildirimleri artık saymıyor.\n"
         L"Görev çubuğu görünürken ya da gizlenirken sanal masaüstü değiştirdiğinizde Gezgin artık çökmüyor.\n"
         L"Ada kapalıyken “Windows görev çubuğu, yalnızca uygulamalar” görev çubuğunun saatini ve tepsi simgelerini koruyor.\n"
         L"Adada bir uygulamanın tepsi simgesine tıklamak artık uygulamanın kendi penceresini adanın altına taşımıyor; tepsi ızgarasında menüsü aşağı doğru açılıyor.\n"
         L"Aynı programın iki tepsi simgesi, örneğin iki AutoHotkey betiği, adada artık karışmıyor: her biri kendi menüsünü açıyor.\n"
         L"Unigram gibi uygulamaların bildirimleri artık metinde “<![CDATA[” göstermiyor.\n"
         L"Başlat menüsünde olmayan bir uygulamanın bildirimine tıklamak, Windows hatası yerine adanın listesini açıyor.",
         L"#개선\n"
         L"Windhawk가 모드를 설치하고 업데이트할 때 필요한 메모리가 약 60MB 줄었어요.\n"
         L"캘린더에 그날의 내 일정을 모두 보여 줘요. 목록은 스크롤돼요(이전에는 4개).\n"
         L"{AiPillLimit}AI 사용량: 캡슐에 Claude Code와 Codex의 어떤 한도를 보여 줄지(한도에 가장 가까운 것, 5시간 세션, 주, 또는 둘 다)와 각각 무엇을 보여 줄지 고를 수 있어요.\n"
         L"{PetLineShift}숨겨진 아일랜드의 Faísca: 슬라이더로 그녀를 화면 가장자리에서 떨어뜨려, 그녀와 빛이 화면 안에 들어오게 해요(Faísca 섹션).\n"
         L"#수정\n"
         L"모드 전체를 검토해 알람, 노래 가사, 날씨, 업데이트, 온라인 캘린더, 모니터 두 대에서의 메모와 폴더, 백업, Dock의 작은 문제를 고쳤어요.\n"
         L"네트워크 폴더가 응답하지 않거나 아주 큰 것(Excel의 많은 셀 등)을 복사해도 섬이 더 이상 멈추지 않아요.\n"
         L"Dock: 열린 앱 아래 점을 끄는 설정이 다시 작동해요(투명 작업 표시줄에는 점이 없어요).\n"
         L"섬의 텍스트 상자에서 이모지가 한 글자로 지워지고 커서도 한 번에 넘어가요.\n"
         L"종을 가운데 단추로 클릭하면 모든 섬의 방해 금지를 한 번에 켜거나 꺼요.\n"
         L"재생 중에서 Windows에 자체 ID를 주는 앱(Eclipse, Telegram 등)의 아이콘과 볼륨 슬라이더가 보여요.\n"
         L"Liquid Glass나 항상 투명한 바가 켜져 있으면 둘 다 안쪽 모서리를 보여 주지 않으므로 '바의 안쪽 모서리'가 이유와 함께 흐리게 표시돼요.\n"
         L"Dock이 아직 작동하지 않는 Windows의 새 작업 표시줄에서는 Dock이 그냥 안 보이는 대신 섬이 한 번 알려 줘요.\n"
         L"아일랜드의 앱 숫자가 아일랜드에서 이미 지우거나 닫은 알림을 더 이상 세지 않습니다.\n"
         L"작업 표시줄이 나타나거나 숨겨지는 순간에 가상 데스크톱을 바꿔도 탐색기가 더 이상 멈추지 않아요.\n"
         L"아일랜드를 끈 상태에서 “Windows 작업 표시줄, 앱만 표시”를 써도 작업 표시줄의 시계와 트레이 아이콘이 남아요.\n"
         L"아일랜드에서 앱의 트레이 아이콘을 클릭해도 앱 자체 창이 아일랜드 아래로 옮겨지지 않고, 트레이 격자에서는 메뉴가 아래로 열려요.\n"
         L"같은 프로그램의 트레이 아이콘 두 개(예: AutoHotkey 스크립트 두 개)가 아일랜드에서 더 이상 섞이지 않고, 각각 자기 메뉴를 열어요.\n"
         L"Unigram 같은 앱의 알림에 더 이상 “<![CDATA[”가 보이지 않아요.\n"
         L"시작 메뉴에 없는 앱의 알림을 클릭하면 Windows 오류 대신 아일랜드의 목록이 열려요.",
         L"#Peningkatan\n"
         L"Windhawk butuh sekitar 60 MB memori lebih sedikit untuk memasang dan memperbarui mod ini.\n"
         L"Kalender menampilkan semua acaramu sendiri dalam sehari, dengan daftar yang bisa digulir (sebelumnya 4).\n"
         L"{AiPillLimit}Penggunaan AI: pilih batas Claude Code dan Codex mana yang ditampilkan kapsul (yang paling dekat batasnya, sesi 5 jam, minggu, atau keduanya) dan apa yang ditampilkan masing-masing.\n"
         L"{PetLineShift}Faísca saat pulau disembunyikan: penggeser menjauhkannya dari tepi layar, agar ia dan cahayanya muat di layar (bagian Faísca).\n"
         L"#Perbaikan\n"
         L"Peninjauan menyeluruh atas mod ini memperbaiki masalah kecil pada alarm, lirik lagu, cuaca, pembaruan, kalender online, catatan dan folder di dua monitor, cadangan, dan dok.\n"
         L"Pulau tidak lagi macet saat folder jaringan berhenti merespons atau saat kamu menyalin sesuatu yang sangat besar (seperti banyak sel di Excel).\n"
         L"Dok: mematikan titik di bawah aplikasi yang terbuka kembali berfungsi (taskbar transparan tidak memilikinya).\n"
         L"Emoji di kotak teks pulau dihapus dan dilewati sebagai satu karakter.\n"
         L"Klik tengah pada lonceng menyalakan atau mematikan Jangan ganggu di semua pulau sekaligus.\n"
         L"Pemutaran menampilkan ikon dan penggeser volume aplikasi yang memberi Windows ID sendiri, seperti Eclipse atau Telegram.\n"
         L"Sudut bagian dalam bilah kini redup, beserta alasannya, saat Liquid Glass atau bilah yang selalu tembus pandang aktif, karena keduanya tidak menampilkannya.\n"
         L"Di bilah tugas baru Windows, tempat dok belum berfungsi, pulau kini memberi tahu sekali alih-alih dok begitu saja tidak muncul.\n"
         L"Angka aplikasi di pulau tidak lagi menghitung notifikasi yang sudah kamu hapus atau tutup di pulau.\n"
         L"Explorer tidak lagi crash saat kamu berpindah desktop virtual tepat ketika taskbar muncul atau tersembunyi.\n"
         L"“Bilah tugas Windows, hanya aplikasi” dengan pulau mati tetap menampilkan jam dan ikon baki di taskbar.\n"
         L"Mengklik ikon baki aplikasi di pulau tidak lagi memindahkan jendela aplikasi itu sendiri ke bawah pulau, dan di kisi baki menunya terbuka ke bawah.\n"
         L"Dua ikon baki dari program yang sama, seperti dua skrip AutoHotkey, tidak lagi tertukar di pulau: masing-masing membuka menunya sendiri.\n"
         L"Notifikasi dari aplikasi seperti Unigram tidak lagi menampilkan “<![CDATA[” di teksnya.\n"
         L"Mengklik notifikasi dari aplikasi yang tidak ada di menu Start membuka daftar pulau, bukan pesan galat Windows.",
         L"#Ulepszenia\n"
         L"Windhawk potrzebuje około 60 MB mniej pamięci, aby zainstalować i zaktualizować moda.\n"
         L"Kalendarz pokazuje wszystkie twoje wydarzenia z danego dnia, a lista się przewija (wcześniej 4).\n"
         L"{AiPillLimit}Użycie AI: wybierz, które limity Claude Code i Codex pokazuje pigułka (najbliższy wyczerpania, sesja 5-godzinna, tydzień albo oba) i co pokazuje każdy z nich.\n"
         L"{PetLineShift}Faísca na ukrytej wyspie: suwak odsuwa ją od krawędzi ekranu, żeby ona i jej blask mieściły się na ekranie (sekcja Faísca).\n"
         L"#Poprawki\n"
         L"Pełny przegląd moda naprawił drobne błędy w alarmach, tekstach piosenek, pogodzie, aktualizacjach, kalendarzach online, notatkach i folderach na dwóch monitorach, kopiach zapasowych i docku.\n"
         L"Wyspa nie zawiesza się już, gdy folder sieciowy przestaje odpowiadać albo gdy kopiujesz coś bardzo dużego (jak wiele komórek w Excelu).\n"
         L"Dock: wyłączenie kropek pod otwartymi aplikacjami znów działa (przezroczysty pasek zadań ich nie ma).\n"
         L"Emoji w polach tekstowych wyspy jest usuwane i przeskakiwane jako jeden znak.\n"
         L"Kliknięcie środkowym przyciskiem w dzwonek włącza lub wyłącza Nie przeszkadzać na wszystkich wyspach naraz.\n"
         L"Odtwarzane pokazuje ikonę i suwak głośności aplikacji, które nadają Windows własny identyfikator, jak Eclipse czy Telegram.\n"
         L"„Wewnętrzne narożniki paska” są wyszarzone, z podanym powodem, gdy włączony jest Liquid Glass lub zawsze przezroczysty pasek, bo żadne z nich ich nie pokazuje.\n"
         L"Na nowym pasku zadań Windows, na którym dock jeszcze nie działa, wyspa raz o tym informuje, zamiast po prostu nie pokazywać docka.\n"
         L"Liczba przy aplikacji na wyspie nie liczy już powiadomień, które zostały wyczyszczone lub odrzucone na wyspie.\n"
         L"Eksplorator nie zawiesza się już przy przełączaniu pulpitu wirtualnego dokładnie wtedy, gdy pasek zadań się pokazuje lub chowa.\n"
         L"„Pasek zadań Windows, tylko aplikacje” przy wyłączonej wyspie zostawia na pasku zegar i ikony zasobnika.\n"
         L"Kliknięcie ikony aplikacji w zasobniku na wyspie nie przenosi już jej własnego okna pod wyspę, a w siatce zasobnika jej menu otwiera się w dół.\n"
         L"Dwie ikony w zasobniku z tego samego programu, na przykład dwa skrypty AutoHotkey, nie mylą się już na wyspie: każda otwiera własne menu.\n"
         L"Powiadomienia z aplikacji takich jak Unigram nie pokazują już „<![CDATA[” w treści.\n"
         L"Kliknięcie powiadomienia aplikacji, której nie ma w menu Start, otwiera listę wyspy zamiast błędu Windows.",
         L"#การปรับปรุง\n"
         L"Windhawk ใช้หน่วยความจำน้อยลงประมาณ 60 MB ในการติดตั้งและอัปเดตม็อด\n"
         L"ปฏิทินแสดงกิจกรรมของคุณทั้งหมดในวันนั้น โดยรายการเลื่อนได้ (เดิม 4 รายการ)\n"
         L"{AiPillLimit}การใช้งาน AI: เลือกได้ว่าแคปซูลจะแสดงขีดจำกัดใดของ Claude Code และ Codex (อันที่ใกล้ขีดจำกัดที่สุด รอบการใช้งาน 5 ชั่วโมง สัปดาห์ หรือทั้งสองอย่าง) และแต่ละอันแสดงอะไร\n"
         L"{PetLineShift}Faísca เมื่อซ่อนเกาะ: แถบเลื่อนช่วยขยับเธอออกจากขอบจอ เพื่อให้เธอและแสงเรืองรองอยู่บนจอครบ (ส่วน Faísca)\n"
         L"#การแก้ไข\n"
         L"การตรวจทานม็อดทั้งหมดได้แก้ปัญหาเล็กน้อยในนาฬิกาปลุก เนื้อเพลง สภาพอากาศ การอัปเดต ปฏิทินออนไลน์ โน้ตและโฟลเดอร์บนจอสองจอ การสำรองข้อมูล และ Dock\n"
         L"เกาะไม่ค้างอีกต่อไปเมื่อโฟลเดอร์เครือข่ายหยุดตอบสนอง หรือเมื่อคุณคัดลอกสิ่งที่ใหญ่มาก (เช่น เซลล์จำนวนมากใน Excel)\n"
         L"Dock: การปิดจุดใต้แอปที่เปิดอยู่กลับมาใช้ได้อีกครั้ง (ทาสก์บาร์แบบโปร่งใสไม่มีจุด)\n"
         L"อีโมจิในช่องข้อความของเกาะจะถูกลบและเลื่อนผ่านเป็นตัวอักษรเดียว\n"
         L"คลิกปุ่มกลางที่กระดิ่งจะเปิดหรือปิดห้ามรบกวนบนทุกเกาะพร้อมกัน\n"
         L"กำลังเล่นแสดงไอคอนและแถบปรับระดับเสียงของแอปที่กำหนด ID ของตัวเองให้ Windows เช่น Eclipse หรือ Telegram\n"
         L"มุมด้านในของแถบจะเป็นสีจางพร้อมบอกเหตุผล เมื่อเปิด Liquid Glass หรือแถบโปร่งใสตลอดเวลา เพราะทั้งสองแบบไม่แสดงมุมนี้\n"
         L"บนทาสก์บาร์ใหม่ของ Windows ที่ Dock ยังใช้ไม่ได้ ตอนนี้เกาะจะแจ้งให้ทราบหนึ่งครั้ง แทนที่ Dock จะไม่ปรากฏเฉยๆ\n"
         L"ตัวเลขของแอปบนเกาะไม่นับการแจ้งเตือนที่คุณล้างหรือปิดบนเกาะแล้วอีกต่อไป\n"
         L"Explorer ไม่ค้างอีกต่อไปเมื่อคุณสลับเดสก์ท็อปเสมือนตอนที่ทาสก์บาร์กำลังแสดงหรือซ่อน\n"
         L"“ทาสก์บาร์ Windows แสดงเฉพาะแอป” เมื่อปิดเกาะไว้ จะยังคงนาฬิกาและไอคอนถาดบนทาสก์บาร์\n"
         L"การคลิกไอคอนถาดของแอปบนเกาะจะไม่ย้ายหน้าต่างของแอปไปไว้ใต้เกาะอีกต่อไป และในตารางถาด เมนูของแอปจะเปิดลงด้านล่าง\n"
         L"ไอคอนถาดสองอันจากโปรแกรมเดียวกัน เช่น สคริปต์ AutoHotkey สองตัว จะไม่สับสนกันบนเกาะอีกต่อไป แต่ละอันจะเปิดเมนูของตัวเอง\n"
         L"การแจ้งเตือนจากแอปอย่าง Unigram จะไม่แสดง “<![CDATA[” ในข้อความอีกต่อไป\n"
         L"การคลิกการแจ้งเตือนของแอปที่ไม่อยู่ในเมนู Start จะเปิดรายการของเกาะแทนข้อผิดพลาดของ Windows",
         L"#改進\n"
         L"Windhawk 安裝和更新此模組時所需的記憶體減少約 60 MB。\n"
         L"行事曆顯示你自己當天的所有活動，清單可捲動（之前為 4 個）。\n"
         L"{AiPillLimit}AI 用量：可選擇膠囊上顯示 Claude Code 和 Codex 的哪個額度（最接近上限的、5 小時使用時段、本週或兩者）以及每個額度顯示什麼。\n"
         L"{PetLineShift}隱藏動態島上的 Faísca：新增滑桿，可讓她離螢幕邊緣遠一些，讓她和光暈都留在螢幕上（Faísca 區段）。\n"
         L"#修正\n"
         L"全面檢查模組後，修正了鬧鐘、歌詞、天氣、更新、線上行事曆、雙螢幕下的筆記與資料夾、備份以及 Dock 的小問題。\n"
         L"當網路資料夾停止回應，或複製非常大的內容（例如 Excel 中大量儲存格）時，動態島不再卡住。\n"
         L"Dock：關閉已開啟應用程式下方的圓點重新生效（透明工作列沒有圓點）。\n"
         L"動態島文字方塊中的表情符號現在會當成一個字元刪除，游標也一次跨過。\n"
         L"用滑鼠中鍵按鈴鐺，可同時在所有動態島上開啟或關閉勿擾模式。\n"
         L"「正在播放」現在會顯示向 Windows 提供自有 ID 的應用程式（如 Eclipse 或 Telegram）的圖示和音量滑桿。\n"
         L"開啟 Liquid Glass 或一律透明的橫條時，「橫條內側圓角」會變灰並顯示原因，因為兩者都不顯示內側圓角。\n"
         L"在 Windows 新版工作列上（Dock 暫不支援），動態島現在會提示一次，而不是讓 Dock 直接不出現。\n"
         L"動態島上應用程式的數字不再計入你已在動態島上清除或關閉的通知。\n"
         L"在工作列顯示或隱藏的同時切換虛擬桌面時，檔案總管不再當掉。\n"
         L"關閉動態島時，「Windows 工作列，只顯示應用程式」會保留工作列的時鐘和系統匣圖示。\n"
         L"在動態島上點擊應用程式的系統匣圖示，不再把應用程式自己的視窗移到動態島下方；在系統匣格線中，它的選單會向下開啟。\n"
         L"同一程式的兩個系統匣圖示（例如兩個 AutoHotkey 指令碼）在動態島上不再混淆：每個都會開啟自己的選單。\n"
         L"來自 Unigram 等應用程式的通知不再在文字中顯示「<![CDATA[」。\n"
         L"點擊不在開始功能表中的應用程式的通知時，會開啟動態島的清單，而不是 Windows 錯誤。"}},
    {L"3.4.0",
     {
         L"#New\n"
         L"Power menu: \"Update and restart\" and \"Update and shut down\" while Windows has updates waiting, like the Start menu's.\n"
         L"{ViceColors}Neon theme (called Vice in 3.3): choose its colors (five palettes or one of yours, the island builds the neon from it). A switch makes its background pure black (OLED screens). Another one puts your own colors (fill, texts and icons) under the neon. A third turns the power menu's pause-menu look off.\n"
         L"{ViceFlow}Neon theme: animated neon, off by default (the colors flow along the line and it glows like real neon; it uses more of the PC). Its speed and strength have their own sliders, 50% the usual.\n"
         L"{LineOpacity}Line opacity also applies to Faísca's small pill when she's alone on the hidden island: at 0%, only she floats at the top of the screen.\n"
         L"{PetRoom}Faísca on the hidden island: a slider for how wide her small pill is beside her (Faísca section, under \"On the line\"); with Line opacity at 0%, only she floats.\n"
         L"{BrightnessStep}Brightness wheel step: how much one notch of the mouse wheel changes the brightness, on the pill and in the control center (1%, 2%, 5% or 10%; 5% as before).\n"
         L"{WeekdayFull}Clock: the weekday can be written in full (like Saturday instead of Sat), with every date order and language; the clock keeps the same width every day (#7562).\n"
         L"{TaskColors}Tasks: give each task a color in its editor (eight colors or none); its circle shows it, in the calendar too (#7776).\n"
         L"{MediaTotalTime}What's playing panel: the time at the right of the song's line can show the whole song's length (3:26) instead of the time left (-2:22), in every style (What's playing tab, Discord).\n"
         L"{MediaTimesAlways}Pixel style of the What's playing panel: the song's times can stay shown all the time, not only under the mouse (What's playing tab, Discord).\n"
         L"{BannerApart}The banner's size can be apart from the island's: with \"Banner size apart from the island\" on, a bigger island no longer makes the notification banners bigger, only Banner size does (Banners tab, #7759).\n"
         L"{LauncherKey}A shortcut can open the apps launcher: turn on \"Shortcut: open the apps launcher\" and record the keys; it opens ready to type, also with its icon off the pill (Apps and tools tab, #7756).\n"
         L"{NoticeBluetoothLow}A Bluetooth headset's battery going under 20% and under 10% shows a low battery notice with its name, like the PC's own; read every few minutes while it's connected, when Windows knows it (off by default; Banners tab, Status notices, #7302).\n"
         L"{BannerTime}How long a banner stays can be chosen: Banner time, 3 to 20 seconds (5 as before; Banners tab, #7302).\n"
         L"{Language}The island speaks Indonesian (Bahasa Indonesia), Polish (Polski), Thai (ไทย) and Traditional Chinese (繁體中文), Windhawk's settings page too: choose one in the General tab, or it follows Windows. The texts are by cslavioindo (#7560), salackij-bit (#7632), notactuallyoak (#7655) and Parkerlu26 (#7698), and each one's GitHub name shows beside the language in the list.\n"
         L"#Improvements\n"
         L"While the island is minimized or hidden as the clock (the Bar too), the Caps Lock, Num Lock and keyboard language bubbles grow out of the line or the clock itself, in its shape, instead of a bubble apart under it (#7520).\n"
         L"{Theme}Neon theme: its texts are easier to read, in Bahnschrift a little wider with the letters apart, still narrower than the other themes' font.\n"
         L"{TrayListSize}Other apps' icons before scrolling is dimmed when the tray icons open as a grid or a list with names, which it doesn't change; the grid's size is its Grid columns.\n"
         L"{ActionPages}A right click on the Wi-Fi / network button opens Windows' Network & internet settings, and the other control center buttons on the pill open their own page (Bluetooth, Night light, Mobile hotspot, Airplane mode, Display, Captions, Accessibility). Turn on \"Right click opens Windows' page\" for it (off by default).\n"
         L"{LyricsInTitle}Lyrics in the title's place: its option and “Title width” now explain that the line gets the title's room, so a bigger “Title width” fits long lines (#7330).\n"
         L"#Fixes\n"
         L"What's playing shows play, pause and the next song a moment after you press them on the island, even when the app tells Windows late (#7627).\n"
         L"A panel opened from the island no longer closes by itself over a game in borderless full screen when the game takes the focus back; it stays until you click outside it or move the mouse away.\n"
         L"{UsageCpuTemp}The processor's temperature no longer shows a fixed figure some motherboards report (like 17° all the time): only a temperature that changes counts, and with none Windows is taken as not reporting it (#7685).\n"
         L"Dock: icons no longer stay empty for apps whose icon comes a moment after they open (like Fortnite or SteelSeries GG with combined taskbar buttons): the dock looks for it again (#7217).\n"
         L"{TimerFill}The timer's fill shows on the Bar's line too, while the Bar is hidden as its line (like on the pill's line).\n"
         L"A new alarm's AM/PM button shows the right one when the time format follows Windows (12 hours there): it read AM even after a click switched it to PM (#7764).\n"
         L"{Tray}An app's tray icon no longer shows twice on the island when the app names it in two ways (like SignalRGB) (#7472).\n"
         L"{OwnNotifications}With \"The island handles notifications\", Windows' banners no longer come back now and then: the island kept giving Windows' \"Do not disturb\" up after it restarted (a monitor change, waking up), when a game or full-screen rule had it on, or after the computer restarted (#7046).\n"
         L"{Glass}The Bar's glass no longer turns solid after the Bar hides and comes back: when Windows' blur fails once, the glass comes back a moment later instead of staying off until the island restarts (#7718).\n"
         L"{BannerMinimized}With the Bar hidden as its line or its small pill with the time, a notification banner now drops out of it instead of a gap below, where the open Bar would be.",
         L"#Novidades\n"
         L"Menu de energia: \"Atualizar e reiniciar\" e \"Atualizar e desligar\" quando o Windows tem atualizações esperando, como no menu Iniciar.\n"
         L"{ViceColors}Tema Neon (o antigo Vice da 3.3): escolha as cores dele (cinco paletas ou uma cor sua, a ilha monta o neon a partir dela). Um interruptor deixa o fundo dele preto puro (telas OLED). Outro põe as suas Cores próprias (fundo, textos e ícones) sob o neon. Um terceiro desliga o visual de menu de pausa do menu de energia.\n"
         L"{ViceFlow}Tema Neon: neon animado, desligado por padrão (as cores correm pela linha e ela brilha como neon de verdade; usa mais o PC). A velocidade e a intensidade dele têm controles próprios, 50% é o normal.\n"
         L"{LineOpacity}A opacidade da linha vale também para a pílula pequena da Faísca quando ela está sozinha na ilha escondida: em 0%, só ela flutua no topo da tela.\n"
         L"{PetRoom}Faísca na ilha escondida: um controle para a largura da pílula pequena em volta dela (seção Faísca, abaixo de \"Na linha\"); com a opacidade da linha em 0%, só ela flutua.\n"
         L"{BrightnessStep}Passo do brilho na roda: quanto um clique da roda do mouse muda o brilho, na pílula e na central de controle (1%, 2%, 5% ou 10%; 5% como antes).\n"
         L"{WeekdayFull}Relógio: o dia da semana pode aparecer por extenso (como sábado em vez de sáb), em qualquer ordem da data e idioma; o relógio fica com a mesma largura todo dia (#7562).\n"
         L"{TaskColors}Tarefas: dê uma cor a cada tarefa no editor dela (oito cores ou nenhuma); o círculo dela mostra a cor, no calendário também (#7776).\n"
         L"{MediaTotalTime}Painel do que está tocando: o tempo à direita da linha da música pode mostrar a duração inteira (3:26) em vez do tempo restante (-2:22), em todos os estilos (aba O que está tocando, Discord).\n"
         L"{MediaTimesAlways}Estilo Pixel do painel do que está tocando: os tempos da música podem ficar sempre visíveis, não só com o mouse em cima (aba O que está tocando, Discord).\n"
         L"{BannerApart}O tamanho do aviso pode ficar separado do da ilha: com \"Tamanho do aviso separado da ilha\" ligado, uma ilha maior não aumenta mais os avisos de notificação, só o Tamanho do aviso (aba Avisos, #7759).\n"
         L"{LauncherKey}Um atalho pode abrir o lançador de apps: ligue \"Atalho: abrir o lançador de apps\" e grave as teclas; ele abre pronto para digitar, também com o ícone fora da pílula (aba Apps e ferramentas, #7756).\n"
         L"{NoticeBluetoothLow}A bateria de um fone Bluetooth caindo abaixo de 20% e de 10% mostra um aviso de bateria fraca com o nome dele, como o do PC; lida a cada poucos minutos enquanto ele está conectado, quando o Windows sabe (desligado por padrão; aba Avisos, Avisos de status, #7302).\n"
         L"{BannerTime}Dá para escolher quanto tempo um aviso fica: Tempo do aviso, de 3 a 20 segundos (5 como antes; aba Avisos, #7302).\n"
         L"{Language}A ilha fala indonésio (Bahasa Indonesia), polonês (Polski), tailandês (ไทย) e chinês tradicional (繁體中文), a página de configurações do Windhawk também: escolha um na aba Geral, ou ela segue o Windows. Os textos são de cslavioindo (#7560), salackij-bit (#7632), notactuallyoak (#7655) e Parkerlu26 (#7698), e o GitHub de cada um aparece ao lado do idioma na lista.\n"
         L"#Melhorias\n"
         L"Com a ilha minimizada ou escondida como relógio (a Barra também), as bolhas do Caps Lock, do Num Lock e do idioma do teclado saem da própria linha ou do relógio, no formato dele, em vez de uma bolha separada embaixo (#7520).\n"
         L"{Theme}Tema Neon: os textos ficaram mais fáceis de ler, na Bahnschrift um pouco mais larga e com as letras separadas, ainda mais estreita que a fonte dos outros temas.\n"
         L"{TrayListSize}Ícones de outros apps antes de rolar fica esmaecido quando os ícones da bandeja abrem em grade ou em lista com nomes, que ele não muda; o tamanho da grade é o de Colunas da grade.\n"
         L"{ActionPages}Um clique direito no botão Wi-Fi / rede abre as configurações de Rede e internet do Windows, e os outros botões da central de controle na pílula abrem a página deles (Bluetooth, Luz noturna, Hotspot móvel, Modo avião, Tela, Legendas, Acessibilidade). Ligue \"Clique direito abre a página do Windows\" para isso (desligado por padrão).\n"
         L"{LyricsInTitle}Letra no lugar do título: a opção dela e a “Largura do título” agora explicam que a linha usa o espaço do título, então com uma “Largura do título” maior cabem linhas longas (#7330).\n"
         L"#Correções\n"
         L"O What's playing mostra o play, a pausa e a próxima música logo depois de você apertar na ilha, mesmo quando o app avisa o Windows atrasado (#7627).\n"
         L"Um painel aberto pela ilha não fecha mais sozinho sobre um jogo em tela cheia sem borda quando o jogo pega o foco de volta; ele fica até você clicar fora ou tirar o mouse dele.\n"
         L"{UsageCpuTemp}A temperatura do processador não mostra mais um número fixo que algumas placas-mãe informam (como 17° o tempo todo): só conta uma temperatura que muda, e sem nenhuma a ilha considera que o Windows não a informa (#7685).\n"
         L"Dock: os ícones não ficam mais vazios para apps cujo ícone chega um pouco depois de abrirem (como Fortnite ou SteelSeries GG com os botões da barra combinados): a dock procura de novo (#7217).\n"
         L"{TimerFill}O preenchimento do timer aparece também na linha da Barra, enquanto a Barra está escondida como linha (como na linha da pílula).\n"
         L"O botão AM/PM de um alarme novo mostra o certo quando o formato da hora segue o Windows (12 horas lá): ele mostrava AM mesmo depois de um clique trocar para PM (#7764).\n"
         L"{Tray}O ícone de um app na bandeja não aparece mais duas vezes na ilha quando o app o identifica de dois jeitos (como o SignalRGB) (#7472).\n"
         L"{OwnNotifications}Com \"A ilha cuida das notificações\", os banners do Windows não voltam mais de vez em quando: a ilha desistia do \"Não incomodar\" do Windows depois de reiniciar (troca de monitor, ao acordar o PC), quando uma regra de jogo ou de tela cheia o tinha ligado, ou depois de reiniciar o computador (#7046).\n"
         L"{Glass}O vidro da Barra não fica mais sólido depois que a Barra se esconde e volta: quando o desfoque do Windows falha uma vez, o vidro volta logo depois em vez de ficar desligado até a ilha reiniciar (#7718).\n"
         L"{BannerMinimized}Com a Barra escondida como linha ou como a pílula pequena com a hora, o banner de notificação agora sai dela, e não mais um pouco abaixo, onde a Barra aberta estaria.",
         L"#新功能\n"
         L"电源菜单：Windows 有待安装的更新时，会像开始菜单一样显示“更新并重启”和“更新并关机”。\n"
         L"{ViceColors}Neon 主题（即 3.3 中的 Vice）：可以选择它的配色（五种调色板或你自己的颜色，灵动岛会据此生成霓虹）。还有一个开关可把背景设为纯黑（适合 OLED 屏幕）。另一个开关可在霓虹之下使用你的自定义颜色（填充、文字和图标）。第三个开关可关闭电源菜单的暂停菜单外观。\n"
         L"{ViceFlow}Neon 主题：动态霓虹，默认关闭（颜色沿着线条流动，像真正的霓虹灯一样发光；会多占用一些电脑资源）。速度和强度各有滑块，50% 为默认。\n"
         L"{LineOpacity}“线条不透明度”现在也作用于隐藏时只有 Faísca 的小胶囊：设为 0% 时，只有她浮在屏幕顶部。\n"
         L"{PetRoom}隐藏灵动岛上的 Faísca：新增滑块，可调整她身边小胶囊的宽度（Faísca 部分，“在线条上”下方）；线条不透明度为 0% 时，只有她浮在上面。\n"
         L"{BrightnessStep}滚轮亮度步长：鼠标滚轮每滚一格改变多少亮度，适用于胶囊和控制中心（1%、2%、5% 或 10%；默认仍为 5%）。\n"
         L"{WeekdayFull}时钟：星期可以显示全称（例如“星期六”而不是“周六”），适用于所有日期顺序和语言；时钟每天保持相同宽度（#7562）。\n"
         L"{TaskColors}任务：可在编辑任务时为它选择颜色（八种颜色或无）；任务的圆圈会显示该颜色，日历中也一样（#7776）。\n"
         L"{MediaTotalTime}“正在播放”面板：歌曲进度线右侧的时间可以显示整首歌的时长（3:26），而不是剩余时间（-2:22），适用于所有样式（“正在播放”选项卡，Discord）。\n"
         L"{MediaTimesAlways}“正在播放”面板的 Pixel 样式：歌曲时间可以始终显示，而不只是在鼠标悬停时（“正在播放”选项卡，Discord）。\n"
         L"{BannerApart}横幅大小可以与灵动岛分开：打开“横幅大小与灵动岛分开”后，放大灵动岛不再让通知横幅变大，只有“横幅大小”会改变它（“横幅”选项卡，#7759）。\n"
         L"{LauncherKey}可以用快捷键打开应用启动器：打开“快捷键：打开应用启动器”并录制按键；它打开后即可直接输入，胶囊上没有它的图标时也可以（“应用和工具”选项卡，#7756）。\n"
         L"{NoticeBluetoothLow}蓝牙耳机电量低于 20% 和 10% 时，会像电脑本身一样显示带有其名称的电量不足提示；连接期间每隔几分钟读取一次（Windows 能提供时）（默认关闭；“横幅”选项卡，状态提示，#7302）。\n"
         L"{BannerTime}可以选择横幅停留多久：“横幅时长”，3 到 20 秒（默认 5 秒，与之前相同；“横幅”选项卡，#7302）。\n"
         L"{Language}灵动岛新增印度尼西亚语（Bahasa Indonesia）、波兰语（Polski）、泰语（ไทย）和繁体中文（繁體中文），Windhawk 的设置页面也一样：在“常规”选项卡中选择，或跟随 Windows。文字由 cslavioindo（#7560）、salackij-bit（#7632）、notactuallyoak（#7655）和 Parkerlu26（#7698）提供，列表中每种语言旁会显示其 GitHub 名称。\n"
         L"#改进\n"
         L"灵动岛最小化或以时钟隐藏时（横条也是），大写锁定、数字锁定和输入法提示会直接从细线或时钟本身展开，保持它的形状，而不是在下面单独出现一个气泡 (#7520)。\n"
         L"{Theme}Neon 主题：文字更易阅读，Bahnschrift 稍微加宽、字母不再挤在一起，但仍比其他主题的字体窄。\n"
         L"{TrayListSize}当托盘图标以网格或带名称的列表打开时，“滚动前显示的其他应用图标数”会变灰，因为它不影响这两种样式；网格的大小由“网格列数”决定。\n"
         L"{ActionPages}右键单击“Wi-Fi / 网络”按钮会打开 Windows 的“网络和 Internet”设置，胶囊上其他控制中心按钮也会打开各自的设置页（蓝牙、夜间模式、移动热点、飞行模式、屏幕、字幕、辅助功能）。需打开“右键打开 Windows 设置页”（默认关闭）。\n"
         L"{LyricsInTitle}歌词代替标题：该选项和“标题宽度”现在说明歌词行使用标题的空间，调大“标题宽度”即可容纳长句（#7330）。\n"
         L"#修复\n"
         L"在灵动岛上按下播放、暂停或下一首后，“正在播放”会立即显示结果，即使应用很晚才通知 Windows (#7627)。\n"
         L"在无边框全屏游戏上，从灵动岛打开的面板不会再因为游戏夺回焦点而自行关闭；它会一直显示，直到你点击外面或把鼠标移开。\n"
         L"{UsageCpuTemp}处理器温度不再显示某些主板报告的固定数值（例如一直是 17°）：只有会变化的温度才算数，如果没有，就视为 Windows 不提供温度（#7685）。\n"
         L"程序坞：对于打开后稍晚才有图标的应用（例如合并任务栏按钮时的 Fortnite 或 SteelSeries GG），图标不再一直空白：程序坞会再次查找图标（#7217）。\n"
         L"{TimerFill}计时器填充现在也会显示在横栏的细线上，即横栏隐藏为细线时（和胶囊的细线一样）。\n"
         L"当时间格式跟随 Windows（Windows 中为 12 小时制）时，新闹钟的 AM/PM 按钮现在会显示正确的值：之前即使点击已切换为 PM，按钮仍显示 AM (#7764)。\n"
         L"{Tray}当应用用两种方式标识同一个托盘图标时（例如 SignalRGB），灵动岛不再显示两次该图标 (#7472)。\n"
         L"{OwnNotifications}开启“由灵动岛处理通知”后，Windows 的横幅不再时不时出现：之前灵动岛在自身重启后（显示器变化、唤醒）、在游戏或全屏规则开启了“勿扰”时，或在电脑重启后，会放弃 Windows 的“勿扰” (#7046)。\n"
         L"{Glass}横栏隐藏后再出现时，玻璃效果不会再变成不透明：Windows 的模糊效果失败一次时，玻璃会在片刻后恢复，而不是一直关闭到灵动岛重新启动（#7718）。\n"
         L"{BannerMinimized}横栏隐藏成线条或带时间的小胶囊时，通知横幅现在从它下方直接落下，而不是隔一段距离、出现在横栏展开时的位置。",
         L"#Neu\n"
         L"Ein/Aus-Menü: „Aktualisieren und neu starten“ und „Aktualisieren und herunterfahren“, solange Windows Updates bereithält, wie im Startmenü.\n"
         L"{ViceColors}Design Neon (in 3.3 hieß es Vice): wähle seine Farben (fünf Paletten oder eine eigene Farbe, aus der die Insel das Neon baut). Ein Schalter macht seinen Hintergrund rein schwarz (OLED-Bildschirme). Ein weiterer legt deine eigenen Farben (Füllung, Texte und Symbole) unter das Neon. Ein dritter schaltet das Pausenmenü-Aussehen des Energiemenüs aus.\n"
         L"{ViceFlow}Design Neon: animiertes Neon, standardmäßig aus (die Farben fließen an der Linie entlang und sie leuchtet wie echtes Neon; das braucht mehr vom PC). Geschwindigkeit und Stärke haben eigene Regler, 50 % ist normal.\n"
         L"{LineOpacity}Die Linientransparenz gilt jetzt auch für Faíscas kleine Pille, wenn sie allein auf der versteckten Insel ist: bei 0 % schwebt nur sie oben am Bildschirm.\n"
         L"{PetRoom}Faísca auf der versteckten Insel: ein Regler dafür, wie breit ihre kleine Pille neben ihr ist (Bereich Faísca, unter „Auf der Linie“); bei 0 % Linientransparenz schwebt nur sie.\n"
         L"{BrightnessStep}Helligkeitsschritt des Mausrads: wie stark eine Raste des Mausrads die Helligkeit ändert, auf der Kapsel und im Kontrollzentrum (1 %, 2 %, 5 % oder 10 %; 5 % wie bisher).\n"
         L"{WeekdayFull}Uhr: Der Wochentag kann ausgeschrieben werden (etwa Samstag statt Sa), in jeder Datumsreihenfolge und Sprache; die Uhr bleibt jeden Tag gleich breit (#7562).\n"
         L"{TaskColors}Aufgaben: Gib jeder Aufgabe in ihrem Editor eine Farbe (acht Farben oder keine); ihr Kreis zeigt sie, auch im Kalender (#7776).\n"
         L"{MediaTotalTime}Wiedergabe-Panel: Die Zeit rechts von der Fortschrittslinie kann die ganze Länge des Songs (3:26) statt der Restzeit (-2:22) zeigen, in jedem Stil (Tab „Wiedergabe“, Discord).\n"
         L"{MediaTimesAlways}Pixel-Stil des Wiedergabe-Panels: Die Zeiten des Songs können immer sichtbar bleiben, nicht nur unter der Maus (Tab „Wiedergabe“, Discord).\n"
         L"{BannerApart}Die Bannergröße kann von der Insel getrennt sein: Mit „Bannergröße getrennt von der Insel“ macht eine größere Insel die Benachrichtigungsbanner nicht mehr größer, nur noch die Bannergröße (Tab „Banner“, #7759).\n"
         L"{LauncherKey}Ein Tastenkürzel kann den App-Starter öffnen: Schalte „Tastenkürzel: App-Starter öffnen“ ein und nimm die Tasten auf; er öffnet sich bereit zum Tippen, auch ohne sein Symbol in der Kapsel (Tab „Apps und Tools“, #7756).\n"
         L"{NoticeBluetoothLow}Fällt der Akku eines Bluetooth-Headsets unter 20 % und unter 10 %, erscheint wie beim PC eine Meldung „Akku schwach“ mit seinem Namen; gelesen alle paar Minuten, solange es verbunden ist, wenn Windows ihn kennt (standardmäßig aus; Tab „Banner“, Statusmeldungen, #7302).\n"
         L"{BannerTime}Wie lange ein Banner bleibt, lässt sich wählen: Bannerdauer, 3 bis 20 Sekunden (5 wie bisher; Tab „Banner“, #7302).\n"
         L"{Language}Die Insel spricht Indonesisch (Bahasa Indonesia), Polnisch (Polski), Thai (ไทย) und traditionelles Chinesisch (繁體中文), auch Windhawks Einstellungsseite: im Tab Allgemein auswählen, oder sie folgt Windows. Die Texte sind von cslavioindo (#7560), salackij-bit (#7632), notactuallyoak (#7655) und Parkerlu26 (#7698), und der GitHub-Name jeder Person steht in der Liste neben der Sprache.\n"
         L"#Verbesserungen\n"
         L"Ist die Insel minimiert oder als Uhr ausgeblendet (die Leiste auch), wachsen die Blasen für Feststelltaste, Num-Taste und Tastatursprache aus der Linie oder der Uhr selbst, in ihrer Form, statt einer eigenen Blase darunter (#7520).\n"
         L"{Theme}Design Neon: Die Texte sind leichter zu lesen, in einer etwas breiteren Bahnschrift mit Abstand zwischen den Buchstaben, immer noch schmaler als die Schrift der anderen Designs.\n"
         L"{TrayListSize}„Symbole anderer Apps vor dem Scrollen“ ist ausgegraut, wenn die Infobereichssymbole als Raster oder als Liste mit Namen öffnen, die es nicht ändert; die Größe des Rasters legen die Rasterspalten fest.\n"
         L"{ActionPages}Ein Rechtsklick auf die Schaltfläche Wi-Fi / Netzwerk öffnet die Windows-Einstellungen für Netzwerk und Internet, und die anderen Kontrollzentrum-Schaltflächen auf der Kapsel öffnen ihre eigene Seite (Bluetooth, Nachtmodus, Mobiler Hotspot, Flugzeugmodus, Bildschirm, Untertitel, Barrierefreiheit). Dafür „Rechtsklick öffnet die Windows-Seite“ einschalten (standardmäßig aus).\n"
         L"{LyricsInTitle}Liedtext an der Stelle des Titels: Seine Option und „Titelbreite“ erklären jetzt, dass die Zeile den Platz des Titels bekommt; mit größerer „Titelbreite“ passen lange Zeilen (#7330).\n"
         L"#Korrekturen\n"
         L"„Läuft gerade“ zeigt Wiedergabe, Pause und den nächsten Titel direkt nach dem Drücken auf der Insel, auch wenn die App es Windows spät meldet (#7627).\n"
         L"Ein von der Insel geöffnetes Panel schließt sich über einem Spiel im randlosen Vollbild nicht mehr von selbst, wenn das Spiel den Fokus zurückholt; es bleibt, bis du daneben klickst oder die Maus wegbewegst.\n"
         L"{UsageCpuTemp}Die Prozessortemperatur zeigt keinen festen Wert mehr, den manche Mainboards melden (etwa ständig 17°): Nur eine Temperatur, die sich ändert, zählt; gibt es keine, gilt sie als von Windows nicht gemeldet (#7685).\n"
         L"Dock: Symbole bleiben nicht mehr leer bei Apps, deren Symbol erst kurz nach dem Start kommt (etwa Fortnite oder SteelSeries GG mit zusammengefassten Taskleistenschaltflächen): Das Dock sucht es erneut (#7217).\n"
         L"{TimerFill}Die Timer-Füllung erscheint jetzt auch auf der Linie der Leiste, während die Leiste als Linie verborgen ist (wie auf der Linie der Kapsel).\n"
         L"Die AM/PM-Taste eines neuen Weckers zeigt den richtigen Wert, wenn das Zeitformat Windows folgt (dort 12 Stunden): Sie zeigte AM, auch nachdem ein Klick auf PM umgeschaltet hatte (#7764).\n"
         L"{Tray}Das Infobereichssymbol einer App erscheint nicht mehr doppelt auf der Insel, wenn die App es auf zwei Arten benennt (wie SignalRGB) (#7472).\n"
         L"{OwnNotifications}Mit „Die Insel übernimmt Benachrichtigungen“ kommen die Banner von Windows nicht mehr ab und zu zurück: Die Insel gab „Nicht stören“ von Windows auf, nachdem sie neu gestartet war (Monitorwechsel, Aufwachen), wenn eine Spiel- oder Vollbildregel es eingeschaltet hatte, oder nach einem Neustart des Computers (#7046).\n"
         L"{Glass}Das Glas der Leiste wird nicht mehr undurchsichtig, wenn sich die Leiste versteckt und wieder zeigt: Schlägt die Unschärfe von Windows einmal fehl, kommt das Glas kurz danach zurück, statt bis zum Neustart der Insel aus zu bleiben (#7718).\n"
         L"{BannerMinimized}Ist die Leiste als Linie oder als kleine Pille mit der Uhrzeit versteckt, fällt ein Benachrichtigungsbanner jetzt direkt aus ihr, statt mit Abstand darunter, wo die offene Leiste wäre.",
         L"#Novedades\n"
         L"Menú de energía: \"Actualizar y reiniciar\" y \"Actualizar y apagar\" cuando Windows tiene actualizaciones pendientes, como en el menú Inicio.\n"
         L"{ViceColors}Tema Neon (el Vice de la 3.3): elige sus colores (cinco paletas o un color tuyo, con el que la isla arma el neón). Un interruptor deja su fondo en negro puro (pantallas OLED). Otro pone tus colores propios (relleno, textos e iconos) bajo el neón. Un tercero apaga el aspecto de menú de pausa del menú de energía.\n"
         L"{ViceFlow}Tema Neon: neón animado, desactivado por defecto (los colores fluyen por la línea y brilla como un neón de verdad; usa más el PC). Su velocidad e intensidad tienen sus propios controles, 50% es lo normal.\n"
         L"{LineOpacity}La opacidad de la línea ahora también vale para la píldora pequeña de Faísca cuando está sola en la isla oculta: al 0 %, solo ella flota arriba de la pantalla.\n"
         L"{PetRoom}Faísca en la isla oculta: un control para el ancho de su píldora pequeña a su alrededor (sección Faísca, bajo \"En la línea\"); con la opacidad de la línea al 0 %, solo ella flota.\n"
         L"{BrightnessStep}Paso del brillo con la rueda: cuánto cambia el brillo cada muesca de la rueda del ratón, en la píldora y en el centro de control (1 %, 2 %, 5 % o 10 %; 5 % como antes).\n"
         L"{WeekdayFull}Reloj: el día de la semana puede aparecer completo (como sábado en lugar de sáb), con cualquier orden de fecha e idioma; el reloj mantiene el mismo ancho todos los días (#7562).\n"
         L"{TaskColors}Tareas: da un color a cada tarea en su editor (ocho colores o ninguno); su círculo lo muestra, también en el calendario (#7776).\n"
         L"{MediaTotalTime}Panel de Reproduciendo: el tiempo a la derecha de la línea de la canción puede mostrar su duración completa (3:26) en vez del tiempo restante (-2:22), en todos los estilos (pestaña Reproduciendo, Discord).\n"
         L"{MediaTimesAlways}Estilo Pixel del panel de Reproduciendo: los tiempos de la canción pueden quedar siempre visibles, no solo con el ratón encima (pestaña Reproduciendo, Discord).\n"
         L"{BannerApart}El tamaño del banner puede ir aparte del de la isla: con «Tamaño del banner aparte de la isla» activado, una isla más grande ya no agranda los banners de notificación, solo lo hace el Tamaño del banner (pestaña Banners, #7759).\n"
         L"{LauncherKey}Un atajo puede abrir el lanzador de apps: activa «Atajo: abrir el lanzador de apps» y graba las teclas; se abre listo para escribir, también sin su icono en la píldora (pestaña Apps y herramientas, #7756).\n"
         L"{NoticeBluetoothLow}Cuando la batería de unos auriculares Bluetooth baja del 20 % y del 10 %, aparece un aviso de batería baja con su nombre, como el del PC; se lee cada pocos minutos mientras están conectados, si Windows la conoce (desactivado por defecto; pestaña Banners, Avisos de estado, #7302).\n"
         L"{BannerTime}Se puede elegir cuánto tiempo se queda un banner: Duración del banner, de 3 a 20 segundos (5 como antes; pestaña Banners, #7302).\n"
         L"{Language}La isla habla indonesio (Bahasa Indonesia), polaco (Polski), tailandés (ไทย) y chino tradicional (繁體中文), también la página de configuración de Windhawk: elige uno en la pestaña General, o sigue a Windows. Los textos son de cslavioindo (#7560), salackij-bit (#7632), notactuallyoak (#7655) y Parkerlu26 (#7698), y el nombre de GitHub de cada uno aparece junto al idioma en la lista.\n"
         L"#Mejoras\n"
         L"Con la isla minimizada u oculta como reloj (la Barra también), las burbujas de Bloq Mayús, Bloq Num y el idioma del teclado salen de la propia línea o del reloj, con su forma, en vez de una burbuja aparte debajo (#7520).\n"
         L"{Theme}Tema Neon: sus textos se leen mejor, en una Bahnschrift un poco más ancha y con las letras separadas, aún más estrecha que la fuente de los otros temas.\n"
         L"{TrayListSize}“Iconos de otras apps antes de desplazar” queda atenuado cuando los iconos de la bandeja se abren en cuadrícula o en lista con nombres, que no cambia; el tamaño de la cuadrícula lo da Columnas de la cuadrícula.\n"
         L"{ActionPages}Un clic derecho en el botón Wi-Fi / red abre la configuración de Red e Internet de Windows, y los demás botones del centro de control en la píldora abren su propia página (Bluetooth, Luz nocturna, Zona con cobertura inalámbrica móvil, Modo avión, Pantalla, Subtítulos, Accesibilidad). Activa «El clic derecho abre la página de Windows» para ello (desactivado por defecto).\n"
         L"{LyricsInTitle}Letra en el lugar del título: su opción y «Ancho del título» ahora explican que la línea usa el espacio del título, así que con más «Ancho del título» caben las líneas largas (#7330).\n"
         L"#Correcciones\n"
         L"Lo que suena muestra reproducir, pausar y la siguiente canción justo después de pulsarlos en la isla, aunque la app avise tarde a Windows (#7627).\n"
         L"Un panel abierto desde la isla ya no se cierra solo sobre un juego a pantalla completa sin bordes cuando el juego recupera el foco; se queda hasta que hagas clic fuera o apartes el ratón.\n"
         L"{UsageCpuTemp}La temperatura del procesador ya no muestra una cifra fija que informan algunas placas base (como 17° todo el tiempo): solo cuenta una temperatura que cambia y, si no hay ninguna, se considera que Windows no la informa (#7685).\n"
         L"Dock: los iconos ya no se quedan vacíos en apps cuyo icono llega un poco después de abrirse (como Fortnite o SteelSeries GG con los botones de la barra de tareas combinados): el dock lo vuelve a buscar (#7217).\n"
         L"{TimerFill}El relleno del temporizador también aparece en la línea de la Barra, mientras la Barra está oculta como línea (como en la línea de la píldora).\n"
         L"El botón AM/PM de una alarma nueva muestra el correcto cuando el formato de hora sigue a Windows (12 horas allí): mostraba AM aunque un clic ya lo hubiera cambiado a PM (#7764).\n"
         L"{Tray}El icono de bandeja de una app ya no aparece dos veces en la isla cuando la app lo identifica de dos formas (como SignalRGB) (#7472).\n"
         L"{OwnNotifications}Con \"La isla se encarga de las notificaciones\", los banners de Windows ya no vuelven de vez en cuando: la isla dejaba el \"No molestar\" de Windows después de reiniciarse (un cambio de monitor, al despertar), cuando una regla de juego o de pantalla completa lo tenía activado, o después de reiniciar el equipo (#7046).\n"
         L"{Glass}El vidrio de la Barra ya no se vuelve sólido cuando la Barra se oculta y vuelve: si el desenfoque de Windows falla una vez, el vidrio vuelve un momento después en lugar de quedar apagado hasta que la isla se reinicia (#7718).\n"
         L"{BannerMinimized}Con la Barra oculta como línea o como la píldora pequeña con la hora, el banner de una notificación ahora sale de ella, y no un poco más abajo, donde estaría la Barra abierta.",
         L"#Новое\n"
         L"Меню питания: «Обновить и перезагрузить» и «Обновить и завершить работу», когда у Windows есть ожидающие обновления, как в меню «Пуск».\n"
         L"{ViceColors}Тема Neon (в 3.3 называлась Vice): выберите её цвета (пять палитр или свой цвет, из которого остров соберёт неон). Переключатель делает её фон чисто чёрным (OLED-экраны). Другой ставит под неон ваши цвета (заливку, тексты и значки). Третий выключает вид меню паузы у меню питания.\n"
         L"{ViceFlow}Тема Neon: анимированный неон, по умолчанию выключен (цвета бегут вдоль линии, и она светится как настоящий неон; сильнее нагружает ПК). Для скорости и яркости есть отдельные ползунки, 50% — обычно.\n"
         L"{LineOpacity}Прозрачность линии теперь действует и на маленькую капсулу Faísca, когда она одна на скрытом острове: при 0% вверху экрана парит только она.\n"
         L"{PetRoom}Faísca на скрытом острове: ползунок ширины её маленькой капсулы вокруг неё (раздел Faísca, под «На линии»); при прозрачности линии 0% парит только она.\n"
         L"{BrightnessStep}Шаг яркости колесом: насколько один щелчок колеса мыши меняет яркость, на капсуле и в центре управления (1%, 2%, 5% или 10%; 5%, как раньше).\n"
         L"{WeekdayFull}Часы: день недели можно показывать полностью (например, «суббота» вместо «сб») при любом порядке даты и языке; ширина часов не меняется изо дня в день (#7562).\n"
         L"{TaskColors}Задачи: в редакторе задачи можно выбрать её цвет (восемь цветов или без цвета); кружок задачи показывает его, в календаре тоже (#7776).\n"
         L"{MediaTotalTime}Панель «Сейчас играет»: время справа от линии песни может показывать её полную длительность (3:26) вместо оставшегося времени (-2:22), во всех стилях (вкладка «Сейчас играет», Discord).\n"
         L"{MediaTimesAlways}Стиль Pixel панели «Сейчас играет»: время песни может быть видно всегда, а не только при наведении мыши (вкладка «Сейчас играет», Discord).\n"
         L"{BannerApart}Размер баннера можно отделить от размера острова: с включённым «Размер баннера отдельно от острова» больший остров больше не увеличивает баннеры уведомлений, их меняет только «Размер баннера» (вкладка «Баннеры», #7759).\n"
         L"{LauncherKey}Средство запуска приложений можно открыть сочетанием клавиш: включите «Сочетание: открыть средство запуска» и запишите клавиши; оно открывается сразу с полем для ввода, даже без своего значка в капсуле (вкладка «Приложения и инструменты», #7756).\n"
         L"{NoticeBluetoothLow}Когда заряд Bluetooth-гарнитуры опускается ниже 20 % и ниже 10 %, появляется уведомление о низком заряде с её названием, как у самого ПК; заряд читается раз в несколько минут, пока она подключена, если Windows его знает (по умолчанию выключено; вкладка «Баннеры», уведомления о состоянии, #7302).\n"
         L"{BannerTime}Можно выбрать, сколько баннер остаётся на экране: «Время баннера», от 3 до 20 секунд (5, как раньше; вкладка «Баннеры», #7302).\n"
         L"{Language}Остров говорит на индонезийском (Bahasa Indonesia), польском (Polski), тайском (ไทย) и традиционном китайском (繁體中文), как и страница настроек Windhawk: выберите язык во вкладке «Общие», или он следует за Windows. Тексты от cslavioindo (#7560), salackij-bit (#7632), notactuallyoak (#7655) и Parkerlu26 (#7698), и имя каждого на GitHub видно рядом с языком в списке.\n"
         L"#Улучшения\n"
         L"Когда остров свёрнут или скрыт до часов (полоса тоже), подсказки Caps Lock, Num Lock и языка клавиатуры вырастают из самой линии или часов, в их форме, а не отдельным пузырём под ними (#7520).\n"
         L"{Theme}Тема Neon: тексты читаются легче — Bahnschrift чуть шире, буквы не слипаются, но шрифт всё ещё уже, чем в других темах.\n"
         L"{TrayListSize}«Значки других приложений до прокрутки» теперь неактивно, когда значки трея открываются сеткой или списком с названиями: на них оно не влияет; размер сетки задают «Столбцы сетки».\n"
         L"{ActionPages}Щелчок правой кнопкой по кнопке «Wi-Fi / сеть» открывает параметры Windows «Сеть и Интернет», а другие кнопки центра управления на капсуле открывают свою страницу (Bluetooth, ночной свет, мобильный хот-спот, режим «в самолёте», дисплей, субтитры, специальные возможности). Для этого включите «Правый щелчок открывает страницу Windows» (по умолчанию выключено).\n"
         L"{LyricsInTitle}Текст на месте названия: эта опция и «Ширина названия» теперь объясняют, что строка занимает место названия, поэтому при большем значении «Ширина названия» длинные строки помещаются (#7330).\n"
         L"#Исправления\n"
         L"«Сейчас играет» показывает воспроизведение, паузу и следующий трек сразу после нажатия на острове, даже если приложение сообщает Windows с опозданием (#7627).\n"
         L"Панель, открытая с острова, больше не закрывается сама поверх игры в безрамочном полноэкранном режиме, когда игра забирает фокус; она остаётся, пока вы не щёлкнете вне её или не уведёте мышь.\n"
         L"{UsageCpuTemp}Температура процессора больше не показывает фиксированное значение, которое сообщают некоторые материнские платы (например, всё время 17°): учитывается только меняющаяся температура, а если такой нет, считается, что Windows её не сообщает (#7685).\n"
         L"Док: значки больше не остаются пустыми у приложений, чей значок появляется чуть позже запуска (например, Fortnite или SteelSeries GG при сгруппированных кнопках панели задач): док ищет его снова (#7217).\n"
         L"{TimerFill}Заполнение таймера теперь видно и на линии панели, пока панель скрыта в линию (как на линии капсулы).\n"
         L"Кнопка AM/PM нового будильника показывает верное значение, когда формат времени следует Windows (там 12 часов): она показывала AM, даже когда щелчок уже переключил на PM (#7764).\n"
         L"{Tray}Значок приложения в трее больше не показывается на острове дважды, когда приложение обозначает его двумя способами (как SignalRGB) (#7472).\n"
         L"{OwnNotifications}С параметром «Остров управляет уведомлениями» баннеры Windows больше не возвращаются время от времени: остров отказывался от режима «Не беспокоить» Windows после своего перезапуска (смена монитора, выход из сна), когда его включало правило для игр или полноэкранных приложений, или после перезагрузки компьютера (#7046).\n"
         L"{Glass}Стекло панели больше не становится сплошным, когда панель скрывается и появляется снова: если размытие Windows один раз не сработало, стекло возвращается через мгновение, а не остаётся выключенным до перезапуска острова (#7718).\n"
         L"{BannerMinimized}Когда панель скрыта в линию или в маленькую капсулу со временем, баннер уведомления теперь выходит прямо из неё, а не ниже, там, где была бы открытая панель.",
         L"#新機能\n"
         L"電源メニュー：Windows に保留中の更新があるとき、スタート メニューと同じように「更新して再起動」と「更新してシャットダウン」が表示されます。\n"
         L"{ViceColors}Neon テーマ（3.3 の Vice）の配色を選べるようになりました（5 つのパレット、または自分の色。アイランドがその色からネオンを作ります）。背景を純黒にするスイッチもあります（OLED 画面向け）。ネオンはそのままで、独自の色（塗りつぶし、文字、アイコン）を使うスイッチもあります。電源メニューのポーズメニュー風の見た目をオフにするスイッチもあります。\n"
         L"{ViceFlow}Neon テーマに動くネオンを追加（既定でオフ）。色がラインに沿って流れ、本物のネオンのように光ります（PC の負荷は増えます）。速さと強さはそれぞれスライダーで調整でき、50% が通常です。\n"
         L"{LineOpacity}「線の不透明度」が、隠れたアイランドに Faísca だけがいるときの小さなピルにも効くようになりました。0% にすると、画面上部に彼女だけが浮かびます。\n"
         L"{PetRoom}隠れたアイランドの Faísca：彼女のまわりの小さなピルの幅を決めるスライダーを追加（Faísca セクション、「ラインの上」の下）。線の不透明度が 0% なら彼女だけが浮かびます。\n"
         L"{BrightnessStep}ホイールの明るさの刻み：マウス ホイール 1 目盛りで明るさをどれだけ変えるかを、カプセルとコントロール センターで選べます（1%、2%、5%、10%。これまでどおり 5% が標準）。\n"
         L"{WeekdayFull}時計：曜日を省略せずに表示できます（「土」ではなく「土曜日」など）。どの日付の順序や言語でも使え、時計の幅は毎日同じです（#7562）。\n"
         L"{TaskColors}タスク：編集画面で各タスクに色を付けられます（8色またはなし）。タスクの丸に色が表示され、カレンダーでも同じです（#7776）。\n"
         L"{MediaTotalTime}「再生中」パネル：曲の進行バーの右の時間に、残り時間（-2:22）ではなく曲全体の長さ（3:26）を表示できます。すべてのスタイルで使えます（「再生中」タブ、Discord）。\n"
         L"{MediaTimesAlways}「再生中」パネルの Pixel スタイル：曲の時間を、マウスを乗せたときだけでなく常に表示できます（「再生中」タブ、Discord）。\n"
         L"{BannerApart}バナーのサイズをアイランドと別にできます。「バナーのサイズをアイランドと別にする」をオンにすると、アイランドを大きくしても通知バナーは大きくならず、「バナーのサイズ」だけで変わります（「バナー」タブ、#7759）。\n"
         L"{LauncherKey}ショートカットでアプリランチャーを開けます。「ショートカット: アプリランチャーを開く」をオンにしてキーを記録すると、すぐ入力できる状態で開きます。カプセルにアイコンがなくても使えます（「アプリとツール」タブ、#7756）。\n"
         L"{NoticeBluetoothLow}Bluetooth ヘッドセットのバッテリーが 20% と 10% を下回ると、PC 本体と同じように名前付きでバッテリー残量低下の通知が出ます。接続中は数分ごとに読み取ります（Windows が把握している場合）（既定ではオフ、「バナー」タブ、状態の通知、#7302）。\n"
         L"{BannerTime}バナーの表示時間を選べます。「バナーの表示時間」で 3〜20 秒（従来どおり既定は 5 秒、「バナー」タブ、#7302）。\n"
         L"{Language}アイランドがインドネシア語（Bahasa Indonesia）、ポーランド語（Polski）、タイ語（ไทย）、繁体字中国語（繁體中文）に対応し、Windhawk の設定ページも同じです。「全般」タブで選ぶか、Windows に合わせます。テキストは cslavioindo（#7560）、salackij-bit（#7632）、notactuallyoak（#7655）、Parkerlu26（#7698）によるもので、一覧の各言語の横にその GitHub 名が表示されます。\n"
         L"#改善\n"
         L"アイランドが最小化または時計だけで隠れているとき（バーも）、Caps Lock・Num Lock・キーボードの言語の吹き出しが、下に別の吹き出しを出すのではなく、ラインや時計そのものから同じ形で広がります (#7520)。\n"
         L"{Theme}Neon テーマ：文字が読みやすくなりました。Bahnschrift を少し広げて文字どうしが離れ、それでもほかのテーマのフォントより細身です。\n"
         L"{TrayListSize}トレイのアイコンをグリッドや名前付きリストで開くときは、「スクロールまでに表示する他のアプリのアイコン数」が淡色表示になります（これらには効かないため）。グリッドの大きさは「グリッドの列数」で決まります。\n"
         L"{ActionPages}「Wi-Fi / ネットワーク」ボタンを右クリックすると Windows の「ネットワークとインターネット」設定が開き、カプセル上のほかのコントロール センター ボタンもそれぞれの設定ページを開きます（Bluetooth、夜間モード、モバイル ホットスポット、機内モード、ディスプレイ、字幕、アクセシビリティ）。「右クリックで Windows の設定ページを開く」をオンにすると使えます（既定ではオフ）。\n"
         L"{LyricsInTitle}曲名の位置の歌詞：このオプションと「タイトルの幅」に、歌詞の行が曲名の幅を使うこと、「タイトルの幅」を広げれば長い行も収まることを説明しました（#7330）。\n"
         L"#修正\n"
         L"アイランドで再生、一時停止、次の曲を押すと、アプリが Windows への通知に遅れても、再生中の表示がすぐに反映されます (#7627)。\n"
         L"ボーダーレス全画面のゲームの上で、ゲームがフォーカスを取り戻してもアイランドから開いたパネルが勝手に閉じなくなりました。外側をクリックするかマウスを離すまで表示されます。\n"
         L"{UsageCpuTemp}一部のマザーボードが返す固定の値（常に 17° など）をプロセッサの温度として表示しなくなりました。変化する温度だけを使い、ない場合は Windows が温度を返さないものとして扱います（#7685）。\n"
         L"Dock：起動から少し遅れてアイコンが用意されるアプリ（タスクバーのボタンを結合したときの Fortnite や SteelSeries GG など）で、アイコンが空のままにならなくなりました。Dock がもう一度アイコンを探します（#7217）。\n"
         L"{TimerFill}バーがラインとして隠れているときも、タイマーの塗りがバーのラインに表示されるようになりました（ピルのラインと同じように）。\n"
         L"時刻の形式が Windows に従う（Windows 側が 12 時間制の）とき、新しいアラームの AM/PM ボタンが正しい表示になりました。クリックで PM に切り替えても AM のままでした (#7764)。\n"
         L"{Tray}アプリが同じトレイアイコンを 2 通りの方法で識別する場合（SignalRGB など）でも、アイランドにアイコンが 2 つ表示されなくなりました (#7472)。\n"
         L"{OwnNotifications}「アイランドが通知を処理」がオンのとき、Windows のバナーがときどき戻ってくることはなくなりました。アイランドの再起動後（モニターの変更、スリープ解除）、ゲームや全画面のルールが「応答不可」をオンにしていたとき、またはコンピューターの再起動後に、アイランドが Windows の「応答不可」を手放していました (#7046)。\n"
         L"{Glass}バーが隠れて再び表示されたとき、バーのガラスが不透明のままになることはなくなりました。Windows のぼかしが一度失敗しても、アイランドの再起動まで止まらず、少しあとにガラスが戻ります（#7718）。\n"
         L"{BannerMinimized}バーが線や時刻の小さなピルに隠れているとき、通知バナーは開いたバーの位置より下ではなく、そこから直接出てくるようになりました。",
         L"#Tính năng mới\n"
         L"Menu nguồn: \"Cập nhật và khởi động lại\" và \"Cập nhật và tắt máy\" khi Windows có bản cập nhật đang chờ, giống menu Start.\n"
         L"{ViceColors}Chủ đề Neon (tên cũ Vice ở 3.3): chọn màu cho nó (năm bảng màu hoặc một màu của bạn, Island dựng neon từ màu đó). Một công tắc làm nền của nó đen tuyền (màn hình OLED). Một công tắc khác dùng màu riêng của bạn (nền, chữ và biểu tượng) dưới lớp neon. Công tắc thứ ba tắt kiểu menu tạm dừng của menu nguồn.\n"
         L"{ViceFlow}Chủ đề Neon: neon chuyển động, mặc định tắt (màu chạy dọc theo đường và nó sáng như neon thật; dùng máy nhiều hơn). Tốc độ và độ mạnh có thanh trượt riêng, 50% là bình thường.\n"
         L"{LineOpacity}Độ mờ của đường giờ áp dụng cả cho viên nhỏ của Faísca khi chỉ có cô ấy trên Island đang ẩn: ở 0%, chỉ còn cô ấy lơ lửng ở đầu màn hình.\n"
         L"{PetRoom}Faísca trên Island đang ẩn: thanh trượt chỉnh độ rộng của viên nhỏ quanh cô ấy (mục Faísca, dưới \"Trên đường\"); khi độ mờ của đường là 0%, chỉ còn cô ấy lơ lửng.\n"
         L"{BrightnessStep}Bước độ sáng khi cuộn: mỗi nấc cuộn chuột thay đổi độ sáng bao nhiêu, trên viên thuốc và trong trung tâm điều khiển (1%, 2%, 5% hoặc 10%; mặc định vẫn là 5%).\n"
         L"{WeekdayFull}Đồng hồ: thứ trong tuần có thể hiện đầy đủ (như Thứ Bảy thay vì T7), với mọi thứ tự ngày và ngôn ngữ; đồng hồ giữ nguyên độ rộng mỗi ngày (#7562).\n"
         L"{TaskColors}Công việc: chọn màu cho từng công việc trong trình sửa của nó (tám màu hoặc không màu); vòng tròn của nó hiện màu đó, cả trong lịch (#7776).\n"
         L"{MediaTotalTime}Bảng Đang phát: thời gian bên phải thanh tiến trình có thể hiện độ dài cả bài (3:26) thay cho thời gian còn lại (-2:22), ở mọi kiểu (tab Đang phát, Discord).\n"
         L"{MediaTimesAlways}Kiểu Pixel của bảng Đang phát: thời gian bài hát có thể luôn hiện, không chỉ khi rê chuột lên (tab Đang phát, Discord).\n"
         L"{BannerApart}Kích thước thông báo nổi có thể tách khỏi Island: khi bật \"Kích thước thông báo nổi tách khỏi Island\", Island lớn hơn không còn làm thông báo nổi to ra, chỉ Kích thước thông báo nổi mới đổi nó (tab Thông báo nổi, #7759).\n"
         L"{LauncherKey}Một phím tắt có thể mở trình khởi chạy ứng dụng: bật \"Phím tắt: mở trình khởi chạy ứng dụng\" rồi ghi phím; nó mở ra sẵn sàng để gõ, kể cả khi biểu tượng của nó không có trên Island (tab Ứng dụng & công cụ, #7756).\n"
         L"{NoticeBluetoothLow}Khi pin tai nghe Bluetooth xuống dưới 20% và dưới 10%, một thông báo pin yếu kèm tên thiết bị hiện ra, giống của PC; pin được đọc vài phút một lần khi đang kết nối, nếu Windows biết (mặc định tắt; tab Thông báo nổi, Báo trạng thái, #7302).\n"
         L"{BannerTime}Có thể chọn thông báo nổi ở lại bao lâu: Thời gian thông báo nổi, từ 3 đến 20 giây (5 như trước; tab Thông báo nổi, #7302).\n"
         L"{Language}Island có thêm tiếng Indonesia (Bahasa Indonesia), tiếng Ba Lan (Polski), tiếng Thái (ไทย) và tiếng Trung phồn thể (繁體中文), cả trang cài đặt của Windhawk: chọn trong tab Chung, hoặc theo Windows. Văn bản do cslavioindo (#7560), salackij-bit (#7632), notactuallyoak (#7655) và Parkerlu26 (#7698) dịch, và tên GitHub của mỗi người hiện cạnh ngôn ngữ trong danh sách.\n"
         L"#Cải tiến\n"
         L"Khi Island thu nhỏ hoặc ẩn chỉ còn đồng hồ (cả thanh Bar), bong bóng Caps Lock, Num Lock và ngôn ngữ bàn phím mọc ra từ chính đường kẻ hoặc đồng hồ, theo hình dạng của nó, thay vì một bong bóng riêng bên dưới (#7520).\n"
         L"{Theme}Chủ đề Neon: chữ dễ đọc hơn, Bahnschrift rộng hơn một chút và các chữ cách nhau, vẫn hẹp hơn phông của các chủ đề khác.\n"
         L"{TrayListSize}“Số biểu tượng hiển thị trước khi cuộn” được làm mờ khi biểu tượng khay mở dạng lưới hoặc danh sách có tên, vì nó không thay đổi hai kiểu này; kích thước lưới do “Số cột của lưới” quyết định.\n"
         L"{ActionPages}Nhấp chuột phải vào nút Wi-Fi / mạng sẽ mở phần cài đặt Mạng và Internet của Windows, và các nút khác của trung tâm điều khiển trên viên thuốc mở trang riêng của chúng (Bluetooth, Ánh sáng ban đêm, Điểm phát sóng di động, Chế độ máy bay, Màn hình, Phụ đề, Trợ năng). Bật \"Nhấp chuột phải mở trang của Windows\" để dùng (mặc định tắt).\n"
         L"{LyricsInTitle}Lời bài hát thay cho tên bài: tùy chọn này và “Chiều rộng tên bài hát” giờ giải thích rằng câu hát dùng chỗ của tên bài, nên tăng “Chiều rộng tên bài hát” sẽ vừa các câu dài (#7330).\n"
         L"#Sửa lỗi\n"
         L"Đang phát hiện play, tạm dừng và bài tiếp theo ngay sau khi bạn bấm trên Island, kể cả khi ứng dụng báo cho Windows muộn (#7627).\n"
         L"Bảng mở từ Island không còn tự đóng trên trò chơi toàn màn hình không viền khi trò chơi lấy lại tiêu điểm; nó ở lại cho đến khi bạn bấm ra ngoài hoặc đưa chuột đi chỗ khác.\n"
         L"{UsageCpuTemp}Nhiệt độ bộ xử lý không còn hiện con số cố định mà một số bo mạch chủ báo (như luôn là 17°): chỉ nhiệt độ có thay đổi mới được tính, nếu không có thì coi như Windows không cung cấp (#7685).\n"
         L"Dock: biểu tượng không còn bị trống với các ứng dụng có biểu tượng xuất hiện muộn một chút sau khi mở (như Fortnite hoặc SteelSeries GG khi gộp nút thanh tác vụ): Dock sẽ tìm lại biểu tượng (#7217).\n"
         L"{TimerFill}Phần tô của hẹn giờ giờ cũng hiện trên đường của Thanh, khi Thanh đang ẩn thành đường (như trên đường của viên).\n"
         L"Nút AM/PM của báo thức mới hiện đúng khi định dạng giờ theo Windows (ở đó là 12 giờ): trước đây nút vẫn ghi AM dù một cú nhấp đã đổi sang PM (#7764).\n"
         L"{Tray}Biểu tượng khay của một ứng dụng không còn hiện hai lần trên đảo khi ứng dụng gọi nó theo hai cách (như SignalRGB) (#7472).\n"
         L"{OwnNotifications}Với \"Island xử lý thông báo\", biểu ngữ của Windows không còn thỉnh thoảng quay lại: trước đây Island bỏ \"Không làm phiền\" của Windows sau khi tự khởi động lại (đổi màn hình, thức dậy), khi quy tắc trò chơi hoặc toàn màn hình đã bật nó, hoặc sau khi máy tính khởi động lại (#7046).\n"
         L"{Glass}Kính của Thanh không còn bị đặc lại khi Thanh ẩn rồi hiện lại: nếu hiệu ứng làm mờ của Windows lỗi một lần, kính sẽ trở lại ngay sau đó thay vì tắt luôn cho đến khi Island khởi động lại (#7718).\n"
         L"{BannerMinimized}Khi Thanh ẩn thành đường kẻ hoặc viên nhỏ có giờ, banner thông báo giờ hiện ra ngay từ đó, không còn cách xa bên dưới ở chỗ Thanh khi mở.",
         L"#Nouveautés\n"
         L"Menu d'alimentation : « Mettre à jour et redémarrer » et « Mettre à jour et arrêter » quand Windows a des mises à jour en attente, comme dans le menu Démarrer.\n"
         L"{ViceColors}Thème Neon (Vice dans la 3.3), choisissez ses couleurs (cinq palettes ou une couleur à vous, à partir de laquelle l'île crée le néon). Un interrupteur rend son fond noir pur (écrans OLED). Un autre met vos couleurs (remplissage, textes et icônes) sous le néon. Un troisième désactive l'aspect menu pause du menu d'alimentation.\n"
         L"{ViceFlow}Thème Neon, néon animé, désactivé par défaut (les couleurs défilent le long de la ligne et elle brille comme un vrai néon, ce qui sollicite davantage le PC). Sa vitesse et son intensité ont leurs propres curseurs, 50 % étant la valeur habituelle.\n"
         L"{LineOpacity}L'opacité de la ligne s'applique aussi à la petite pilule de Faísca quand elle est seule sur l'île masquée : à 0 %, elle seule flotte en haut de l'écran.\n"
         L"{PetRoom}Faísca sur l'île masquée : un curseur pour la largeur de sa petite pilule autour d'elle (section Faísca, sous « Sur la ligne ») ; avec l'opacité de la ligne à 0 %, elle seule flotte.\n"
         L"{BrightnessStep}Pas de luminosité à la molette : de combien un cran de la molette change la luminosité, sur la pilule et dans le centre de contrôle (1 %, 2 %, 5 % ou 10 % ; 5 % comme avant).\n"
         L"{WeekdayFull}Horloge : le jour de la semaine peut s'écrire en entier (comme samedi au lieu de sam.), avec tous les ordres de date et toutes les langues ; l'horloge garde la même largeur chaque jour (#7562).\n"
         L"{TaskColors}Tâches : donnez une couleur à chaque tâche dans son éditeur (huit couleurs ou aucune) ; son cercle l'affiche, dans le calendrier aussi (#7776).\n"
         L"{MediaTotalTime}Panneau Lecture en cours : le temps à droite de la ligne du morceau peut afficher sa durée totale (3:26) au lieu du temps restant (-2:22), dans tous les styles (onglet Lecture en cours, Discord).\n"
         L"{MediaTimesAlways}Style Pixel du panneau Lecture en cours : les temps du morceau peuvent rester visibles en permanence, pas seulement sous la souris (onglet Lecture en cours, Discord).\n"
         L"{BannerApart}La taille de la bannière peut être séparée de celle de l'île : avec « Taille de la bannière séparée de l'île » activé, une île plus grande ne grossit plus les bannières de notification, seule la Taille de la bannière le fait (onglet Bannières, #7759).\n"
         L"{LauncherKey}Un raccourci peut ouvrir le lanceur d'apps : activez « Raccourci : ouvrir le lanceur d'apps » et enregistrez les touches ; il s'ouvre prêt à taper, même sans son icône sur la pilule (onglet Apps et outils, #7756).\n"
         L"{NoticeBluetoothLow}Quand la batterie d'un casque Bluetooth passe sous 20 % puis sous 10 %, un avis de batterie faible avec son nom s'affiche, comme celui du PC ; elle est lue toutes les quelques minutes tant qu'il est connecté, si Windows la connaît (désactivé par défaut ; onglet Bannières, avis d'état, #7302).\n"
         L"{BannerTime}La durée d'affichage d'une bannière se choisit : Durée de la bannière, de 3 à 20 secondes (5 comme avant ; onglet Bannières, #7302).\n"
         L"{Language}L'île parle indonésien (Bahasa Indonesia), polonais (Polski), thaï (ไทย) et chinois traditionnel (繁體中文), la page des paramètres de Windhawk aussi : choisissez-en un dans l'onglet Général, ou elle suit Windows. Les textes sont de cslavioindo (#7560), salackij-bit (#7632), notactuallyoak (#7655) et Parkerlu26 (#7698), et le nom GitHub de chacun s'affiche à côté de la langue dans la liste.\n"
         L"#Améliorations\n"
         L"Quand l'île est réduite ou cachée en horloge (la barre aussi), les bulles de Verr. Maj, Verr. Num et de la langue du clavier sortent de la ligne ou de l'horloge elle-même, dans sa forme, au lieu d'une bulle à part en dessous (#7520).\n"
         L"{Theme}Thème Neon, ses textes se lisent mieux : la Bahnschrift un peu plus large, les lettres séparées, toujours plus étroite que la police des autres thèmes.\n"
         L"{TrayListSize}« Icônes des autres apps avant le défilement » est grisé quand les icônes de la zone de notification s'ouvrent en grille ou en liste avec noms, qu'il ne change pas ; la taille de la grille se règle avec Colonnes de la grille.\n"
         L"{ActionPages}Un clic droit sur le bouton Wi-Fi / réseau ouvre les paramètres Réseau et Internet de Windows, et les autres boutons du centre de contrôle sur la pilule ouvrent leur propre page (Bluetooth, Éclairage nocturne, Point d'accès sans fil mobile, Mode Avion, Écran, Sous-titres, Accessibilité). Activez « Le clic droit ouvre la page de Windows » pour cela (désactivé par défaut).\n"
         L"{LyricsInTitle}Paroles à la place du titre : leur option et « Largeur du titre » expliquent maintenant que la ligne prend la place du titre ; avec une « Largeur du titre » plus grande, les longues lignes tiennent (#7330).\n"
         L"#Corrections\n"
         L"La lecture en cours affiche lecture, pause et le morceau suivant juste après les avoir pressés sur l'île, même quand l'app prévient Windows en retard (#7627).\n"
         L"Un panneau ouvert depuis l'île ne se ferme plus tout seul au-dessus d'un jeu en plein écran sans bordure quand le jeu reprend le focus ; il reste jusqu'à un clic à l'extérieur ou quand la souris s'en éloigne.\n"
         L"{UsageCpuTemp}La température du processeur n'affiche plus une valeur fixe que certaines cartes mères indiquent (comme 17° en permanence) : seule une température qui change compte, et sans elle Windows est considéré comme ne la fournissant pas (#7685).\n"
         L"Dock : les icônes ne restent plus vides pour les apps dont l'icône arrive un peu après leur ouverture (comme Fortnite ou SteelSeries GG avec les boutons de la barre des tâches regroupés) : le dock la cherche de nouveau (#7217).\n"
         L"{TimerFill}Le remplissage du minuteur s'affiche aussi sur la ligne de la barre, quand la barre est masquée en ligne (comme sur la ligne de la pilule).\n"
         L"Le bouton AM/PM d'une nouvelle alarme affiche la bonne valeur quand le format de l'heure suit Windows (12 heures là-bas) : il affichait AM même après qu'un clic l'avait passé à PM (#7764).\n"
         L"{Tray}L'icône d'une app dans la zone de notification ne s'affiche plus deux fois sur l'île quand l'app la désigne de deux façons (comme SignalRGB) (#7472).\n"
         L"{OwnNotifications}Avec « L'île gère les notifications », les bannières de Windows ne reviennent plus de temps en temps : l'île abandonnait le « Ne pas déranger » de Windows après avoir redémarré (changement d'écran, sortie de veille), quand une règle de jeu ou de plein écran l'avait activé, ou après un redémarrage de l'ordinateur (#7046).\n"
         L"{Glass}Le verre de la barre ne devient plus opaque quand la barre se cache puis revient : si le flou de Windows échoue une fois, le verre revient un instant après au lieu de rester éteint jusqu'au redémarrage de l'île (#7718).\n"
         L"{BannerMinimized}Avec la barre cachée en ligne ou en petite pilule avec l'heure, la bannière d'une notification sort maintenant de celle-ci, et non plus un peu plus bas, là où serait la barre ouverte.",
         L"#Yeni\n"
         L"Güç menüsü: Windows'un bekleyen güncellemeleri varsa Başlat menüsündeki gibi \"Güncelle ve yeniden başlat\" ve \"Güncelle ve kapat\".\n"
         L"{ViceColors}Neon teması (3.3'teki Vice): renklerini seç (beş palet ya da kendi rengin, ada neonu ondan oluşturur). Bir anahtar arka planını saf siyah yapar (OLED ekranlar). Bir diğeri kendi renklerini (dolgu, metinler ve simgeler) neonun altına koyar. Üçüncüsü güç menüsünün duraklatma menüsü görünümünü kapatır.\n"
         L"{ViceFlow}Neon teması: hareketli neon, varsayılan olarak kapalı (renkler çizgi boyunca akar ve gerçek neon gibi parlar; PC'yi daha çok kullanır). Hızı ve yoğunluğu için ayrı kaydırıcılar var, %50 normal.\n"
         L"{LineOpacity}Çizgi opaklığı artık gizli adada yalnız olduğunda Faísca'nın küçük hapına da uygulanıyor: %0'da ekranın üstünde yalnızca o süzülür.\n"
         L"{PetRoom}Gizli adada Faísca: etrafındaki küçük hapın genişliği için bir kaydırıcı (Faísca bölümü, \"Çizgide\" altında); çizgi opaklığı %0 iken yalnızca o süzülür.\n"
         L"{BrightnessStep}Tekerlekle parlaklık adımı: fare tekerleğinin bir çentiğinin parlaklığı ne kadar değiştireceği, kapsülde ve denetim merkezinde (%1, %2, %5 veya %10; önceki gibi %5).\n"
         L"{WeekdayFull}Saat: haftanın günü tam yazılabilir (Cmt yerine Cumartesi gibi), her tarih sırası ve dilde; saat her gün aynı genişlikte kalır (#7562).\n"
         L"{TaskColors}Görevler: her göreve düzenleyicisinde bir renk ver (sekiz renk ya da hiçbiri); dairesi bu rengi gösterir, takvimde de (#7776).\n"
         L"{MediaTotalTime}Şimdi çalan paneli: şarkı çizgisinin sağındaki süre, kalan süre (-2:22) yerine şarkının tüm uzunluğunu (3:26) gösterebilir; tüm stillerde (Şimdi çalan sekmesi, Discord).\n"
         L"{MediaTimesAlways}Şimdi çalan panelinin Pixel stili: şarkı süreleri yalnızca fare üzerindeyken değil, her zaman görünebilir (Şimdi çalan sekmesi, Discord).\n"
         L"{BannerApart}Başlık bildirimi boyutu adadan ayrı olabilir: \"Başlık bildirimi boyutu adadan ayrı\" açıkken daha büyük bir ada başlık bildirimlerini artık büyütmez, onları yalnızca Başlık bildirimi boyutu değiştirir (Başlık bildirimleri sekmesi, #7759).\n"
         L"{LauncherKey}Bir kısayol uygulama başlatıcıyı açabilir: \"Kısayol: uygulama başlatıcıyı aç\" seçeneğini açıp tuşları kaydedin; yazmaya hazır açılır, simgesi kapsülde olmasa da (Uygulamalar ve araçlar sekmesi, #7756).\n"
         L"{NoticeBluetoothLow}Bir Bluetooth kulaklığın pili %20'nin ve %10'un altına düştüğünde, bilgisayarınki gibi adıyla birlikte bir pil azaldı uyarısı görünür; bağlıyken birkaç dakikada bir okunur, Windows biliyorsa (varsayılan olarak kapalı; Başlık bildirimleri sekmesi, Durum uyarıları, #7302).\n"
         L"{BannerTime}Bir başlık bildiriminin ne kadar kalacağı seçilebilir: Başlık bildirimi süresi, 3 ile 20 saniye arası (eskisi gibi 5; Başlık bildirimleri sekmesi, #7302).\n"
         L"{Language}Ada artık Endonezce (Bahasa Indonesia), Lehçe (Polski), Tayca (ไทย) ve Geleneksel Çince (繁體中文) konuşuyor, Windhawk'ın ayarlar sayfası da: Genel sekmesinden birini seçin ya da Windows'u izlesin. Metinler cslavioindo (#7560), salackij-bit (#7632), notactuallyoak (#7655) ve Parkerlu26 (#7698) tarafından hazırlandı; her birinin GitHub adı listede dilin yanında görünüyor.\n"
         L"#İyileştirmeler\n"
         L"Ada küçültüldüğünde ya da yalnızca saat olarak gizlendiğinde (Çubuk da), Caps Lock, Num Lock ve klavye dili baloncukları altta ayrı bir baloncuk yerine çizginin ya da saatin kendisinden, onun şeklinde çıkıyor (#7520).\n"
         L"{Theme}Neon teması: yazılar daha kolay okunuyor; Bahnschrift biraz daha geniş ve harfler ayrık, yine de diğer temaların yazı tipinden dar.\n"
         L"{TrayListSize}Tepsi simgeleri ızgara ya da adlı liste olarak açıldığında “Kaydırmadan önce diğer uygulamaların simgeleri” soluk görünür, çünkü bunları değiştirmez; ızgaranın boyutunu Izgara sütunları belirler.\n"
         L"{ActionPages}Wi-Fi / ağ düğmesine sağ tıklamak Windows'un Ağ ve internet ayarlarını açar; kapsüldeki diğer denetim merkezi düğmeleri de kendi sayfalarını açar (Bluetooth, Gece ışığı, Mobil etkin nokta, Uçak modu, Ekran, Altyazılar, Erişilebilirlik). Bunun için \"Sağ tık Windows sayfasını açar\" seçeneğini açın (varsayılan olarak kapalı).\n"
         L"{LyricsInTitle}Başlığın yerinde şarkı sözü: seçeneği ve “Başlık genişliği” artık satırın başlığın yerini kullandığını açıklıyor; “Başlık genişliği” artırılınca uzun satırlar sığar (#7330).\n"
         L"#Düzeltmeler\n"
         L"Çalan içerik, adada oynat, duraklat ve sonraki şarkıya bastığınız anda gösteriliyor; uygulama Windows'a geç bildirse bile (#7627).\n"
         L"Adadan açılan bir panel, kenarlıksız tam ekran bir oyunun üstünde oyun odağı geri aldığında artık kendiliğinden kapanmıyor; dışına tıklayana ya da fareyi uzaklaştırana kadar açık kalıyor.\n"
         L"{UsageCpuTemp}İşlemci sıcaklığı artık bazı anakartların bildirdiği sabit bir değeri (sürekli 17° gibi) göstermiyor: yalnızca değişen bir sıcaklık sayılıyor, hiç yoksa Windows'un bunu bildirmediği kabul ediliyor (#7685).\n"
         L"Dock: simgesi açıldıktan biraz sonra gelen uygulamalarda (görev çubuğu düğmeleri birleştirilmişken Fortnite veya SteelSeries GG gibi) simgeler artık boş kalmıyor: dock simgeyi yeniden arıyor (#7217).\n"
         L"{TimerFill}Zamanlayıcının dolgusu artık çubuk çizgi olarak gizliyken çubuğun çizgisinde de görünür (hapın çizgisindeki gibi).\n"
         L"Saat biçimi Windows'u izlediğinde (orada 12 saat) yeni bir alarmın AM/PM düğmesi doğru olanı gösterir: bir tıklama PM'e çevirdikten sonra bile AM yazıyordu (#7764).\n"
         L"{Tray}Bir uygulamanın tepsi simgesi, uygulama onu iki farklı şekilde tanımladığında (SignalRGB gibi) adada artık iki kez görünmüyor (#7472).\n"
         L"{OwnNotifications}\"Ada bildirimleri yönetir\" açıkken Windows'un afişleri artık ara sıra geri gelmiyor: ada kendini yeniden başlattıktan sonra (monitör değişikliği, uykudan uyanma), bir oyun ya da tam ekran kuralı onu açmışken veya bilgisayar yeniden başlatıldıktan sonra Windows'un \"Rahatsız etmeyin\" modunu bırakıyordu (#7046).\n"
         L"{Glass}Çubuk gizlenip geri geldiğinde çubuğun camı artık opak kalmıyor: Windows'un bulanıklığı bir kez başarısız olursa cam, ada yeniden başlayana kadar kapalı kalmak yerine kısa süre sonra geri geliyor (#7718).\n"
         L"{BannerMinimized}Çubuk çizgi ya da saatli küçük hap olarak gizliyken bir bildirim afişi artık açık çubuğun olacağı yerde biraz aşağıda değil, doğrudan ondan çıkıyor.",
         L"#새 기능\n"
         L"전원 메뉴: Windows에 대기 중인 업데이트가 있으면 시작 메뉴처럼 \"업데이트 후 다시 시작\"과 \"업데이트 후 종료\"가 나와요.\n"
         L"{ViceColors}Neon 테마(3.3의 Vice): 색을 고를 수 있어요(팔레트 다섯 가지 또는 내 색, 아일랜드가 그 색으로 네온을 만들어요). 스위치로 배경을 완전한 검은색으로 바꿀 수 있어요(OLED 화면). 다른 스위치로 네온은 그대로 두고 직접 지정한 색(채우기, 텍스트, 아이콘)을 쓸 수 있어요. 세 번째 스위치로 전원 메뉴의 일시정지 메뉴 모양을 끌 수 있어요.\n"
         L"{ViceFlow}Neon 테마: 움직이는 네온, 기본값 꺼짐(색이 선을 따라 흐르고 진짜 네온처럼 빛나요. PC를 더 많이 써요). 속도와 강도는 각각 슬라이더로 조절하며 50%가 기본이에요.\n"
         L"{LineOpacity}선 불투명도가 숨겨진 아일랜드에 Faísca만 있을 때의 작은 알약에도 적용돼요. 0%로 하면 화면 위에 그녀만 떠 있어요.\n"
         L"{PetRoom}숨겨진 아일랜드의 Faísca: 그녀 주변 작은 알약의 너비를 정하는 슬라이더(Faísca 섹션, \"선 위에\" 아래). 선 불투명도가 0%면 그녀만 떠 있어요.\n"
         L"{BrightnessStep}휠 밝기 단계: 마우스 휠 한 칸이 밝기를 얼마나 바꿀지 캡슐과 제어 센터에서 정해요(1%, 2%, 5%, 10%; 기본은 예전처럼 5%).\n"
         L"{WeekdayFull}시계: 요일을 줄이지 않고 표시할 수 있어요(“토” 대신 “토요일” 등). 모든 날짜 순서와 언어에서 쓸 수 있고, 시계 너비는 매일 같아요(#7562).\n"
         L"{TaskColors}할 일: 편집 화면에서 할 일마다 색을 지정할 수 있어요(8가지 색 또는 없음). 할 일의 원에 색이 표시되고, 캘린더에서도 마찬가지예요(#7776).\n"
         L"{MediaTotalTime}재생 중 패널: 노래 진행선 오른쪽 시간에 남은 시간(-2:22) 대신 노래 전체 길이(3:26)를 보여줄 수 있어요. 모든 스타일에서 돼요(재생 중 탭, Discord).\n"
         L"{MediaTimesAlways}재생 중 패널의 Pixel 스타일: 노래 시간을 마우스를 올릴 때만이 아니라 항상 보여줄 수 있어요(재생 중 탭, Discord).\n"
         L"{BannerApart}배너 크기를 아일랜드와 따로 둘 수 있어요. \"배너 크기를 아일랜드와 따로\" 를 켜면 아일랜드를 키워도 알림 배너는 커지지 않고, 배너 크기로만 바뀌어요(배너 탭, #7759).\n"
         L"{LauncherKey}바로 가기 키로 앱 런처를 열 수 있어요. \"바로 가기: 앱 런처 열기\"를 켜고 키를 녹음하면 바로 입력할 수 있는 상태로 열려요. 캡슐에 아이콘이 없어도 돼요(앱 및 도구 탭, #7756).\n"
         L"{NoticeBluetoothLow}Bluetooth 헤드셋 배터리가 20%와 10% 아래로 내려가면 PC와 같은 배터리 부족 알림이 기기 이름과 함께 표시돼요. 연결되어 있는 동안 몇 분마다 읽어요(Windows가 알 때)(기본값은 꺼짐, 배너 탭, 상태 알림, #7302).\n"
         L"{BannerTime}배너가 머무는 시간을 고를 수 있어요. 배너 표시 시간, 3~20초(기본은 예전처럼 5초, 배너 탭, #7302).\n"
         L"{Language}아일랜드가 인도네시아어(Bahasa Indonesia), 폴란드어(Polski), 태국어(ไทย), 번체 중국어(繁體中文)를 지원해요. Windhawk 설정 페이지도 마찬가지예요. 일반 탭에서 고르거나 Windows를 따르게 할 수 있어요. 텍스트는 cslavioindo(#7560), salackij-bit(#7632), notactuallyoak(#7655), Parkerlu26(#7698)가 만들었고, 목록에서 각 언어 옆에 그 사람의 GitHub 이름이 보여요.\n"
         L"#개선\n"
         L"아일랜드가 최소화되거나 시계만 남기고 숨겨졌을 때(바도), Caps Lock, Num Lock, 키보드 언어 말풍선이 아래에 따로 뜨지 않고 선이나 시계 자체에서 같은 모양으로 커져요(#7520).\n"
         L"{Theme}Neon 테마: 글자가 더 잘 읽혀요. Bahnschrift를 조금 넓혀 글자끼리 붙지 않고, 그래도 다른 테마의 글꼴보다 좁아요.\n"
         L"{TrayListSize}트레이 아이콘이 격자나 이름이 있는 목록으로 열릴 때는 \"스크롤 전에 표시할 다른 앱의 아이콘\"이 흐리게 표시돼요. 이 두 방식에는 적용되지 않기 때문이에요. 격자의 크기는 \"격자 열\"로 정해요.\n"
         L"{ActionPages}Wi-Fi / 네트워크 버튼을 오른쪽 클릭하면 Windows의 네트워크 및 인터넷 설정이 열리고, 캡슐에 있는 다른 제어 센터 버튼도 각자의 설정 페이지를 열어요(Bluetooth, 야간 모드, 모바일 핫스팟, 비행기 모드, 디스플레이, 자막, 접근성). \"오른쪽 클릭으로 Windows 페이지 열기\"를 켜야 해요(기본값은 꺼짐).\n"
         L"{LyricsInTitle}제목 자리의 가사: 이 옵션과 “제목 너비”에 가사 줄이 제목 자리를 쓴다는 설명을 넣었어요. “제목 너비”를 늘리면 긴 줄도 들어가요(#7330).\n"
         L"#수정\n"
         L"아일랜드에서 재생, 일시 정지, 다음 곡을 누르면 앱이 Windows에 늦게 알려도 재생 중 표시가 바로 바뀌어요(#7627).\n"
         L"테두리 없는 전체 화면 게임 위에서 게임이 포커스를 다시 가져가도 아일랜드에서 연 패널이 저절로 닫히지 않아요. 바깥을 클릭하거나 마우스를 치울 때까지 그대로 있어요.\n"
         L"{UsageCpuTemp}일부 메인보드가 보고하는 고정된 값(항상 17° 등)을 더 이상 프로세서 온도로 표시하지 않아요. 변하는 온도만 사용하고, 없으면 Windows가 온도를 보고하지 않는 것으로 봐요(#7685).\n"
         L"Dock: 열린 뒤 조금 늦게 아이콘이 생기는 앱(작업 표시줄 단추를 합칠 때의 Fortnite나 SteelSeries GG 등)에서 아이콘이 더 이상 비어 있지 않아요. Dock이 아이콘을 다시 찾아요(#7217).\n"
         L"{TimerFill}바가 선으로 숨겨져 있을 때도 타이머 채우기가 바의 선에 보여요(알약의 선처럼요).\n"
         L"시간 형식이 Windows를 따를 때(Windows가 12시간제일 때) 새 알람의 AM/PM 버튼이 올바르게 보여요. 클릭으로 PM으로 바꿔도 AM으로 보였어요 (#7764).\n"
         L"{Tray}앱이 같은 트레이 아이콘을 두 가지 방식으로 알릴 때(SignalRGB처럼) 섬에 아이콘이 두 번 보이지 않아요 (#7472).\n"
         L"{OwnNotifications}\"아일랜드가 알림을 처리해요\"가 켜져 있을 때 Windows 배너가 가끔 다시 나타나지 않아요. 아일랜드가 다시 시작된 뒤(모니터 변경, 절전 해제), 게임이나 전체 화면 규칙이 \"방해 금지\"를 켰을 때, 또는 컴퓨터를 다시 시작한 뒤 아일랜드가 Windows의 \"방해 금지\"를 놓아 버렸어요 (#7046).\n"
         L"{Glass}바가 숨겨졌다가 다시 나타날 때 바의 유리가 더 이상 불투명해지지 않습니다. Windows의 흐림 효과가 한 번 실패해도 아일랜드를 다시 시작할 때까지 꺼져 있지 않고 잠시 후 유리가 돌아옵니다(#7718).\n"
         L"{BannerMinimized}바가 선이나 시간이 있는 작은 알약으로 숨겨져 있을 때, 알림 배너가 이제 열린 바의 위치보다 아래가 아니라 그곳에서 바로 나옵니다.",
         L"#Baru\n"
         L"Menu daya: \"Perbarui dan mulai ulang\" dan \"Perbarui dan matikan\" saat Windows memiliki pembaruan yang menunggu, seperti di menu Start.\n"
         L"{ViceColors}Tema Neon (bernama Vice di 3.3): pilih warnanya (lima palet atau satu warna Anda, pulau membuat neon dari warna itu). Satu sakelar membuat latarnya hitam pekat (layar OLED). Sakelar lain menempatkan warna Anda sendiri (isian, teks, dan ikon) di bawah neon. Sakelar ketiga mematikan tampilan menu jeda pada menu daya.\n"
         L"{ViceFlow}Tema Neon: neon beranimasi, nonaktif secara default (warna mengalir di sepanjang garis dan bersinar seperti neon sungguhan; lebih membebani PC). Kecepatan dan kekuatannya punya penggeser sendiri, 50% adalah normal.\n"
         L"{LineOpacity}Opasitas garis juga berlaku untuk kapsul kecil Faísca saat dia sendirian di pulau yang tersembunyi: pada 0%, hanya dia yang melayang di bagian atas layar.\n"
         L"{PetRoom}Faísca di pulau yang tersembunyi: penggeser untuk lebar kapsul kecil di sampingnya (bagian Faísca, di bawah \"Di garis\"); dengan Opasitas garis 0%, hanya dia yang melayang.\n"
         L"{BrightnessStep}Langkah roda kecerahan: seberapa banyak satu putaran roda mouse mengubah kecerahan, di kapsul dan di pusat kontrol (1%, 2%, 5% atau 10%; 5% seperti sebelumnya).\n"
         L"{WeekdayFull}Jam: nama hari bisa ditulis lengkap (seperti Sabtu, bukan Sab), dengan semua urutan tanggal dan bahasa; lebar jam tetap sama setiap hari (#7562).\n"
         L"{TaskColors}Tugas: beri setiap tugas warna di editornya (delapan warna atau tanpa warna); lingkarannya menampilkan warna itu, di kalender juga (#7776).\n"
         L"{MediaTotalTime}Panel Pemutaran: waktu di kanan garis lagu bisa menampilkan durasi lagu penuh (3:26), bukan sisa waktu (-2:22), di setiap gaya (tab Pemutaran, Discord).\n"
         L"{MediaTimesAlways}Gaya Pixel pada panel Pemutaran: waktu lagu bisa selalu tampil, tidak hanya saat mouse di atasnya (tab Pemutaran, Discord).\n"
         L"{BannerApart}Ukuran banner bisa terpisah dari ukuran pulau: dengan \"Ukuran banner terpisah dari pulau\" aktif, pulau yang lebih besar tidak lagi memperbesar banner notifikasi, hanya Ukuran banner yang mengubahnya (tab Banner, #7759).\n"
         L"{LauncherKey}Pintasan dapat membuka peluncur aplikasi: aktifkan \"Pintasan: buka peluncur aplikasi\" lalu rekam tombolnya; peluncur terbuka siap untuk mengetik, juga saat ikonnya tidak ada di kapsul (tab Aplikasi dan alat, #7756).\n"
         L"{NoticeBluetoothLow}Baterai headset Bluetooth yang turun di bawah 20% dan di bawah 10% menampilkan pemberitahuan baterai lemah dengan namanya, seperti milik PC; dibaca setiap beberapa menit selama terhubung, jika Windows mengetahuinya (nonaktif secara bawaan; tab Banner, Pemberitahuan status, #7302).\n"
         L"{BannerTime}Lama banner tampil bisa dipilih: Durasi banner, 3 sampai 20 detik (5 seperti sebelumnya; tab Banner, #7302).\n"
         L"{Language}Pulau kini berbahasa Indonesia (Bahasa Indonesia), Polandia (Polski), Thai (ไทย) dan Tionghoa Tradisional (繁體中文), halaman pengaturan Windhawk juga: pilih di tab Umum, atau mengikuti Windows. Teksnya dibuat oleh cslavioindo (#7560), salackij-bit (#7632), notactuallyoak (#7655) dan Parkerlu26 (#7698), dan nama GitHub masing-masing tampil di samping bahasanya dalam daftar.\n"
         L"#Peningkatan\n"
         L"Saat pulau diminimalkan atau disembunyikan sebagai jam (Bilah juga), gelembung Caps Lock, Num Lock, dan bahasa keyboard tumbuh dari garis atau jam itu sendiri, mengikuti bentuknya, alih-alih gelembung terpisah di bawahnya (#7520).\n"
         L"{Theme}Tema Neon: teksnya lebih mudah dibaca, dengan Bahnschrift sedikit lebih lebar dan huruf yang lebih renggang, tetap lebih sempit dari font tema lain.\n"
         L"{TrayListSize}Ikon aplikasi lain sebelum digulir kini redup saat ikon tray terbuka sebagai kisi atau daftar dengan nama, karena opsi ini tidak mengubahnya; ukuran kisi diatur oleh Kolom kisi.\n"
         L"{ActionPages}Klik kanan pada tombol Wi-Fi / jaringan membuka pengaturan Jaringan & internet Windows, dan tombol pusat kontrol lainnya di kapsul membuka halamannya sendiri (Bluetooth, Lampu malam, Hotspot seluler, Mode pesawat, Tampilan, Teks takarir, Aksesibilitas). Aktifkan \"Klik kanan membuka halaman Windows\" untuk ini (nonaktif secara bawaan).\n"
         L"{LyricsInTitle}Lirik di posisi judul: opsinya dan \"Lebar judul\" kini menjelaskan bahwa baris lirik memakai ruang judul, jadi \"Lebar judul\" yang lebih besar memuat baris panjang (#7330).\n"
         L"#Perbaikan\n"
         L"Pemutaran menampilkan putar, jeda, dan lagu berikutnya sesaat setelah Anda menekannya di pulau, meski aplikasi terlambat memberi tahu Windows (#7627).\n"
         L"Panel yang dibuka dari pulau tidak lagi tertutup sendiri di atas game layar penuh tanpa batas saat game mengambil fokus kembali; panel tetap terbuka sampai Anda mengklik di luarnya atau menjauhkan mouse.\n"
         L"{UsageCpuTemp}Suhu prosesor tidak lagi menampilkan angka tetap yang dilaporkan sebagian motherboard (seperti 17° terus-menerus): hanya suhu yang berubah yang dihitung, dan tanpa itu Windows dianggap tidak melaporkannya (#7685).\n"
         L"Dok: ikon tidak lagi kosong untuk aplikasi yang ikonnya muncul sesaat setelah dibuka (seperti Fortnite atau SteelSeries GG dengan tombol bilah tugas yang digabung): dok mencarinya lagi (#7217).\n"
         L"{TimerFill}Isian pengatur waktu juga tampil di garis Bilah, saat Bilah disembunyikan sebagai garis (seperti pada garis kapsul).\n"
         L"Tombol AM/PM pada alarm baru menampilkan yang benar saat format waktu mengikuti Windows (12 jam di sana): tombol tetap menampilkan AM meski sudah diklik menjadi PM (#7764).\n"
         L"{Tray}Ikon tray sebuah aplikasi tidak lagi tampil dua kali di pulau saat aplikasi menamainya dengan dua cara (seperti SignalRGB) (#7472).\n"
         L"{OwnNotifications}Dengan \"Pulau menangani notifikasi\", banner Windows tidak lagi sesekali muncul kembali: pulau melepaskan \"Jangan ganggu\" Windows setelah dimulai ulang (pergantian monitor, bangun dari tidur), saat aturan game atau layar penuh telah mengaktifkannya, atau setelah komputer dimulai ulang (#7046).\n"
         L"{Glass}Kaca Bilah tidak lagi menjadi pekat setelah Bilah bersembunyi lalu muncul lagi: jika blur Windows gagal sekali, kaca kembali sesaat kemudian, bukan mati sampai pulau dimulai ulang (#7718).\n"
         L"{BannerMinimized}Saat Bilah disembunyikan sebagai garis atau pil kecil berisi jam, banner notifikasi kini keluar langsung darinya, bukan agak jauh di bawah, di tempat Bilah yang terbuka.",
         L"#Nowości\n"
         L"Menu zasilania: „Aktualizuj i uruchom ponownie” oraz „Aktualizuj i zamknij system”, gdy Windows ma oczekujące aktualizacje, jak w menu Start.\n"
         L"{ViceColors}Motyw Neon (w 3.3 nazywał się Vice): wybierz jego kolory (pięć palet albo twój kolor, z którego wyspa buduje neon). Jeden przełącznik daje czysto czarne tło (ekrany OLED). Drugi kładzie twoje własne kolory (wypełnienie, teksty i ikony) pod neon. Trzeci wyłącza wygląd menu pauzy w menu zasilania.\n"
         L"{ViceFlow}Motyw Neon: animowany neon, domyślnie wyłączony (kolory płyną wzdłuż linii, która świeci jak prawdziwy neon; bardziej obciąża komputer). Szybkość i siła mają własne suwaki, 50% to zwykła wartość.\n"
         L"{LineOpacity}Krycie linii dotyczy też małej pigułki Faíski, gdy jest sama na ukrytej wyspie: przy 0% u góry ekranu unosi się tylko ona.\n"
         L"{PetRoom}Faísca na ukrytej wyspie: suwak szerokości jej małej pigułki obok niej (sekcja Faísca, pod „Na linii”); przy Kryciu paska 0% unosi się tylko ona.\n"
         L"{BrightnessStep}Krok kółka jasności: o ile jeden ząbek kółka myszy zmienia jasność, na pigułce i w centrum sterowania (1%, 2%, 5% lub 10%; 5% jak dotąd).\n"
         L"{WeekdayFull}Zegar: dzień tygodnia może być pisany w pełni (np. sobota zamiast sob.), przy każdej kolejności daty i w każdym języku; zegar ma codziennie tę samą szerokość (#7562).\n"
         L"{TaskColors}Zadania: nadaj każdemu zadaniu kolor w jego edytorze (osiem kolorów lub żaden); pokazuje go kółko zadania, także w kalendarzu (#7776).\n"
         L"{MediaTotalTime}Panel Odtwarzane: czas po prawej stronie linii utworu może pokazywać całą długość utworu (3:26) zamiast pozostałego czasu (-2:22), w każdym stylu (karta Odtwarzane, Discord).\n"
         L"{MediaTimesAlways}Styl Pixel panelu Odtwarzane: czasy utworu mogą być zawsze widoczne, nie tylko pod myszą (karta Odtwarzane, Discord).\n"
         L"{BannerApart}Rozmiar banera może być niezależny od wyspy: z włączonym „Rozmiar banera niezależny od wyspy” większa wyspa nie powiększa już banerów powiadomień, robi to tylko Rozmiar banera (karta Banery, #7759).\n"
         L"{LauncherKey}Skrót może otwierać program uruchamiający: włącz „Skrót: otwórz program uruchamiający” i nagraj klawisze; otwiera się gotowy do pisania, także gdy jego ikony nie ma na pigułce (karta Aplikacje i narzędzia, #7756).\n"
         L"{NoticeBluetoothLow}Gdy bateria słuchawek Bluetooth spadnie poniżej 20% i poniżej 10%, pojawia się komunikat o słabej baterii z ich nazwą, jak dla komputera; odczyt co kilka minut, gdy są połączone i Windows zna poziom (domyślnie wyłączone; karta Banery, Komunikaty o stanie, #7302).\n"
         L"{BannerTime}Można wybrać, jak długo zostaje baner: Czas banera, od 3 do 20 sekund (5 jak dotąd; karta Banery, #7302).\n"
         L"{Language}Wyspa mówi po indonezyjsku (Bahasa Indonesia), polsku (Polski), tajsku (ไทย) i w chińskim tradycyjnym (繁體中文), strona ustawień Windhawk też: wybierz język na karcie Ogólne albo zostaw ten z Windows. Teksty przygotowali cslavioindo (#7560), salackij-bit (#7632), notactuallyoak (#7655) i Parkerlu26 (#7698), a nazwa GitHub każdego z nich widnieje obok języka na liście.\n"
         L"#Ulepszenia\n"
         L"Gdy wyspa jest zminimalizowana lub ukryta do zegara (pasek też), dymki Caps Lock, Num Lock i języka klawiatury wyrastają z samej linii lub zegara, w ich kształcie, zamiast osobnego dymka pod spodem (#7520).\n"
         L"{Theme}Motyw Neon: teksty czyta się łatwiej, w Bahnschrift nieco szerszym i z rozstawionymi literami, wciąż węższym niż czcionka innych motywów.\n"
         L"{TrayListSize}Ikony innych aplikacji przed przewijaniem są wyszarzone, gdy ikony obszaru powiadomień otwierają się jako siatka lub lista z nazwami, bo tego nie zmieniają; rozmiar siatki ustawiają Kolumny siatki.\n"
         L"{ActionPages}Kliknięcie prawym przyciskiem przycisku Wi-Fi / sieci otwiera ustawienia Sieć i internet w Windows, a pozostałe przyciski centrum sterowania na pigułce otwierają własne strony (Bluetooth, Oświetlenie nocne, Mobilny punkt dostępu, Tryb samolotowy, Ekran, Napisy, Ułatwienia dostępu). Włącz w tym celu „Prawy przycisk otwiera stronę Windows” (domyślnie wyłączone).\n"
         L"{LyricsInTitle}Tekst utworu w miejscu tytułu: jego opcja i „Szerokość tytułu” wyjaśniają teraz, że wers zajmuje miejsce tytułu, więc większa „Szerokość tytułu” mieści długie wersy (#7330).\n"
         L"#Poprawki\n"
         L"Odtwarzane pokazuje odtwarzanie, pauzę i następny utwór chwilę po naciśnięciu ich na wyspie, nawet gdy aplikacja informuje Windows z opóźnieniem (#7627).\n"
         L"Panel otwarty z wyspy nie zamyka się już sam nad grą w trybie pełnoekranowym bez ramek, gdy gra odzyskuje fokus; zostaje, dopóki nie klikniesz poza nim lub nie odsuniesz myszy.\n"
         L"{UsageCpuTemp}Temperatura procesora nie pokazuje już stałej wartości podawanej przez niektóre płyty główne (np. ciągle 17°): liczy się tylko temperatura, która się zmienia, a bez niej uznaje się, że Windows jej nie podaje (#7685).\n"
         L"Dock: ikony nie zostają już puste dla aplikacji, których ikona pojawia się chwilę po otwarciu (jak Fortnite czy SteelSeries GG przy połączonych przyciskach paska zadań): dock szuka jej ponownie (#7217).\n"
         L"{TimerFill}Wypełnienie minutnika widać też na linii paska, gdy pasek jest ukryty do linii (jak na linii pigułki).\n"
         L"Przycisk AM/PM nowego alarmu pokazuje właściwą wartość, gdy format godziny idzie za Windows (tam 12-godzinny): pokazywał AM nawet po przełączeniu kliknięciem na PM (#7764).\n"
         L"{Tray}Ikona aplikacji z obszaru powiadomień nie pojawia się już dwa razy na wyspie, gdy aplikacja nazywa ją na dwa sposoby (jak SignalRGB) (#7472).\n"
         L"{OwnNotifications}Przy „Wyspa obsługuje powiadomienia” banery Windows nie wracają już od czasu do czasu: wyspa porzucała tryb „Nie przeszkadzać” Windows po swoim ponownym uruchomieniu (zmiana monitora, wybudzenie), gdy włączyła go reguła gry lub pełnego ekranu, albo po ponownym uruchomieniu komputera (#7046).\n"
         L"{Glass}Szkło paska nie staje się już nieprzezroczyste, gdy pasek się chowa i wraca: gdy rozmycie Windows raz zawiedzie, szkło wraca chwilę później zamiast zostać wyłączone do ponownego uruchomienia wyspy (#7718).\n"
         L"{BannerMinimized}Gdy pasek jest schowany jako linia lub mała pigułka z godziną, baner powiadomienia wysuwa się teraz prosto z niej, a nie trochę niżej, tam gdzie byłby otwarty pasek.",
         L"#ใหม่\n"
         L"เมนูเปิด/ปิดเครื่อง: \"อัปเดตและรีสตาร์ท\" และ \"อัปเดตและปิดเครื่อง\" เมื่อ Windows มีอัปเดตรออยู่ เหมือนในเมนูเริ่ม\n"
         L"{ViceColors}ธีม Neon (ชื่อ Vice ในเวอร์ชัน 3.3): เลือกสีได้ (จานสีห้าแบบหรือสีของคุณเอง แล้วเกาะจะสร้างนีออนจากสีนั้น) สวิตช์หนึ่งทำให้พื้นหลังเป็นสีดำสนิท (จอ OLED) อีกสวิตช์ใช้สีของคุณเอง (พื้น ข้อความ และไอคอน) ใต้นีออน สวิตช์ที่สามปิดรูปแบบเมนูหยุดเกมของเมนูเปิด/ปิดเครื่อง\n"
         L"{ViceFlow}ธีม Neon: นีออนเคลื่อนไหว ค่าเริ่มต้นปิด (สีไหลไปตามเส้นและเรืองแสงเหมือนนีออนจริง ใช้ทรัพยากรพีซีมากขึ้น) ความเร็วและความแรงมีแถบเลื่อนของตัวเอง 50% คือปกติ\n"
         L"{LineOpacity}ความทึบของเส้นใช้กับแคปซูลเล็กของ Faísca ด้วย เมื่อเธออยู่ตัวเดียวบนเกาะที่ซ่อนไว้: ที่ 0% จะมีแค่เธอลอยอยู่ที่ด้านบนของหน้าจอ\n"
         L"{PetRoom}Faísca บนเกาะที่ซ่อนอยู่: แถบเลื่อนปรับความกว้างของแคปซูลเล็กข้างตัวเธอ (ส่วน Faísca ใต้ \"บนเส้น\") เมื่อความทึบของเส้นเป็น 0% จะมีแค่เธอลอยอยู่\n"
         L"{BrightnessStep}ระดับความสว่างต่อการหมุนลูกกลิ้ง: การหมุนลูกกลิ้งเมาส์หนึ่งขั้นจะเปลี่ยนความสว่างเท่าใด บนแคปซูลและในศูนย์ควบคุม (1%, 2%, 5% หรือ 10% ค่าเดิมคือ 5%)\n"
         L"{WeekdayFull}นาฬิกา: แสดงชื่อวันแบบเต็มได้ (เช่น วันเสาร์ แทน ส.) ใช้ได้กับทุกลำดับวันที่และทุกภาษา และนาฬิกาจะกว้างเท่าเดิมทุกวัน (#7562)\n"
         L"{TaskColors}รายการงาน: กำหนดสีให้แต่ละงานในหน้าแก้ไขได้ (แปดสีหรือไม่ใช้สี) วงกลมของงานจะแสดงสีนั้น ในปฏิทินด้วย (#7776)\n"
         L"{MediaTotalTime}แผงกำลังเล่น: เวลาทางขวาของเส้นเพลงแสดงความยาวทั้งเพลง (3:26) แทนเวลาที่เหลือ (-2:22) ได้ ในทุกสไตล์ (แท็บกำลังเล่น, Discord)\n"
         L"{MediaTimesAlways}สไตล์ Pixel ของแผงกำลังเล่น: แสดงเวลาเพลงไว้ตลอดได้ ไม่ใช่เฉพาะเมื่อชี้เมาส์ (แท็บกำลังเล่น, Discord)\n"
         L"{BannerApart}ขนาดแบนเนอร์แยกจากขนาดเกาะได้: เมื่อเปิด \"ขนาดแบนเนอร์แยกจากเกาะ\" เกาะที่ใหญ่ขึ้นจะไม่ทำให้แบนเนอร์การแจ้งเตือนใหญ่ขึ้นอีก มีแค่ ขนาดแบนเนอร์ ที่เปลี่ยนได้ (แท็บแบนเนอร์, #7759)\n"
         L"{LauncherKey}ทางลัดเปิดตัวเปิดแอปได้: เปิด \"ทางลัด: เปิดตัวเปิดแอป\" แล้วบันทึกปุ่ม ตัวเปิดแอปจะเปิดพร้อมให้พิมพ์ทันที แม้ไม่มีไอคอนบนแคปซูล (แท็บแอปและเครื่องมือ, #7756)\n"
         L"{NoticeBluetoothLow}เมื่อแบตเตอรี่หูฟัง Bluetooth ต่ำกว่า 20% และต่ำกว่า 10% จะแสดงการแจ้งแบตเตอรี่ต่ำพร้อมชื่ออุปกรณ์ เหมือนของพีซี โดยอ่านค่าทุกไม่กี่นาทีขณะเชื่อมต่อ เมื่อ Windows รู้ค่า (ปิดไว้เป็นค่าเริ่มต้น, แท็บแบนเนอร์, ข้อความแจ้งสถานะ, #7302)\n"
         L"{BannerTime}เลือกระยะเวลาที่แบนเนอร์แสดงได้: ระยะเวลาแบนเนอร์ 3 ถึง 20 วินาที (ค่าเดิมคือ 5 แท็บแบนเนอร์, #7302)\n"
         L"{Language}เกาะพูดภาษาอินโดนีเซีย (Bahasa Indonesia) โปแลนด์ (Polski) ไทย (ไทย) และจีนตัวเต็ม (繁體中文) ได้แล้ว รวมถึงหน้าการตั้งค่าของ Windhawk: เลือกได้ในแท็บทั่วไป หรือให้ตาม Windows ข้อความโดย cslavioindo (#7560), salackij-bit (#7632), notactuallyoak (#7655) และ Parkerlu26 (#7698) และชื่อ GitHub ของแต่ละคนจะแสดงข้างภาษาในรายการ\n"
         L"#การปรับปรุง\n"
         L"เมื่อเกาะถูกย่อหรือซ่อนเหลือแค่นาฬิกา (แบบแถบด้วย) บับเบิล Caps Lock, Num Lock และภาษาของแป้นพิมพ์จะขยายออกมาจากเส้นหรือนาฬิกาโดยตรงตามรูปทรงนั้น แทนที่จะเป็นบับเบิลแยกด้านล่าง (#7520)\n"
         L"{Theme}ธีม Neon: อ่านข้อความได้ง่ายขึ้น ด้วย Bahnschrift ที่กว้างขึ้นเล็กน้อยและตัวอักษรห่างกันขึ้น แต่ยังแคบกว่าฟอนต์ของธีมอื่น\n"
         L"{TrayListSize}จำนวนไอคอนแอปอื่นก่อนเริ่มเลื่อนจะจางลงเมื่อไอคอนถาดระบบเปิดเป็นตารางหรือรายการพร้อมชื่อ เพราะตัวเลือกนี้ไม่มีผล ขนาดตารางกำหนดโดยจำนวนคอลัมน์ตาราง\n"
         L"{ActionPages}คลิกขวาที่ปุ่ม Wi-Fi / เครือข่ายจะเปิดการตั้งค่าเครือข่ายและอินเทอร์เน็ตของ Windows และปุ่มอื่นของศูนย์ควบคุมบนแคปซูลจะเปิดหน้าของตัวเอง (บลูทูธ, แสงกลางคืน, ฮอตสปอตมือถือ, โหมดเครื่องบิน, จอแสดงผล, คำบรรยายสด, การเข้าถึง) เปิด \"คลิกขวาเปิดหน้าของ Windows\" เพื่อใช้งาน (ปิดไว้เป็นค่าเริ่มต้น)\n"
         L"{LyricsInTitle}เนื้อเพลงแทนชื่อเพลง: ตัวเลือกนี้และ \"ความกว้างชื่อเพลง\" อธิบายแล้วว่าบรรทัดใช้พื้นที่ของชื่อเพลง ดังนั้น \"ความกว้างชื่อเพลง\" ที่มากขึ้นจะแสดงบรรทัดยาวได้ (#7330)\n"
         L"#การแก้ไข\n"
         L"กำลังเล่นแสดงการเล่น หยุดชั่วคราว และเพลงถัดไปทันทีหลังจากคุณกดบนเกาะ แม้แอปจะแจ้ง Windows ช้า (#7627)\n"
         L"แผงที่เปิดจากเกาะไม่ปิดเองอีกต่อไปเมื่ออยู่เหนือเกมแบบเต็มจอไร้ขอบแล้วเกมดึงโฟกัสกลับ แผงจะค้างไว้จนกว่าคุณจะคลิกด้านนอกหรือเลื่อนเมาส์ออก\n"
         L"{UsageCpuTemp}อุณหภูมิโปรเซสเซอร์ไม่แสดงค่าคงที่ที่เมนบอร์ดบางรุ่นรายงานอีกต่อไป (เช่น 17° ตลอดเวลา): นับเฉพาะอุณหภูมิที่เปลี่ยนแปลง และถ้าไม่มี จะถือว่า Windows ไม่ได้รายงานค่านี้ (#7685)\n"
         L"Dock: ไอคอนไม่ว่างเปล่าอีกต่อไปสำหรับแอปที่ไอคอนมาช้ากว่าการเปิดเล็กน้อย (เช่น Fortnite หรือ SteelSeries GG เมื่อรวมปุ่มบนทาสก์บาร์): Dock จะค้นหาไอคอนอีกครั้ง (#7217)\n"
         L"{TimerFill}สีเติมของตัวจับเวลาแสดงบนเส้นของแถบด้วย ขณะที่แถบถูกซ่อนเหลือเป็นเส้น (เหมือนบนเส้นของแคปซูล)\n"
         L"ปุ่ม AM/PM ของนาฬิกาปลุกใหม่แสดงค่าที่ถูกต้องเมื่อรูปแบบเวลาตาม Windows (ที่ตั้งเป็น 12 ชั่วโมง): ก่อนหน้านี้แสดง AM แม้คลิกเปลี่ยนเป็น PM แล้ว (#7764)\n"
         L"{Tray}ไอคอนถาดระบบของแอปไม่แสดงซ้ำสองครั้งบนเกาะอีกต่อไป เมื่อแอปตั้งชื่อไอคอนสองแบบ (เช่น SignalRGB) (#7472)\n"
         L"{OwnNotifications}เมื่อเปิด \"เกาะจัดการการแจ้งเตือน\" แบนเนอร์ของ Windows จะไม่กลับมาแสดงเป็นครั้งคราวอีกต่อไป: ก่อนหน้านี้เกาะปล่อยโหมด \"ห้ามรบกวน\" ของ Windows หลังจากเริ่มใหม่ (เปลี่ยนจอ ตื่นจากโหมดพัก) เมื่อกฎของเกมหรือเต็มจอเปิดโหมดนี้ไว้ หรือหลังรีสตาร์ทคอมพิวเตอร์ (#7046)\n"
         L"{Glass}กระจกของแถบไม่กลายเป็นสีทึบอีกต่อไปหลังจากแถบซ่อนแล้วกลับมา: เมื่อการเบลอของ Windows ล้มเหลวหนึ่งครั้ง กระจกจะกลับมาในอีกครู่เดียว แทนที่จะปิดอยู่จนกว่าเกาะจะเริ่มใหม่ (#7718)\n"
         L"{BannerMinimized}เมื่อแถบซ่อนเป็นเส้นหรือแคปซูลเล็กที่มีเวลา แบนเนอร์การแจ้งเตือนจะออกมาจากตรงนั้นโดยตรง ไม่ใช่ห่างลงไปตรงตำแหน่งที่แถบเปิดอยู่",
         L"#新功能\n"
         L"電源選單：Windows 有待安裝的更新時，會像開始功能表一樣顯示「更新並重新啟動」和「更新並關機」。\n"
         L"{ViceColors}Neon 主題（3.3 中叫 Vice）：可選擇顏色（五種調色盤或你自己的顏色，動態島會據此產生霓虹）。一個開關讓背景變成純黑（OLED 螢幕）。另一個開關在霓虹下使用你自己的顏色（填色、文字和圖示）。第三個開關可關閉電源選單的暫停選單外觀。\n"
         L"{ViceFlow}Neon 主題：動態霓虹，預設關閉（顏色沿線條流動，像真正的霓虹燈一樣發光；會使用較多電腦資源）。速度和強度各有滑桿，50% 為一般。\n"
         L"{LineOpacity}線條不透明度也會套用到 Faísca 獨自待在隱藏的動態島上時的小膠囊：設為 0% 時，螢幕頂端只有她浮著。\n"
         L"{PetRoom}隱藏的動態島上的 Faísca：新增滑桿調整她身旁小膠囊的寬度（Faísca 區段，「在線條上」下方）；線條不透明度為 0% 時，只有她浮著。\n"
         L"{BrightnessStep}滾輪亮度調整幅度：滑鼠滾輪每轉一格改變多少亮度，適用於膠囊和控制中心（1%、2%、5% 或 10%；預設 5%，與之前相同）。\n"
         L"{WeekdayFull}時鐘：星期可以顯示完整名稱（例如「星期六」而非「週六」），適用所有日期順序和語言；時鐘每天保持相同寬度（#7562）。\n"
         L"{TaskColors}待辦事項：可在編輯器中為每項待辦事項設定顏色（八種顏色或無）；其圓圈會顯示該顏色，行事曆中也是（#7776）。\n"
         L"{MediaTotalTime}「正在播放」面板：歌曲進度線右側的時間可顯示整首歌的長度（3:26），而非剩餘時間（-2:22），適用所有樣式（「正在播放」分頁，Discord）。\n"
         L"{MediaTimesAlways}「正在播放」面板的 Pixel 樣式：歌曲時間可一直顯示，而不只在滑鼠停留時（「正在播放」分頁，Discord）。\n"
         L"{BannerApart}橫幅大小可與動態島分開：開啟「橫幅大小與動態島分開」後，較大的動態島不會再讓通知橫幅變大，只有「橫幅大小」會影響（「橫幅」分頁，#7759）。\n"
         L"{LauncherKey}快速鍵可開啟應用程式啟動器：開啟「快速鍵：開啟應用程式啟動器」並錄製按鍵；啟動器開啟後即可直接輸入，即使膠囊上沒有其圖示也可以（「應用程式和工具」分頁，#7756）。\n"
         L"{NoticeBluetoothLow}藍牙耳機電量低於 20% 和低於 10% 時，會像電腦本身一樣顯示含裝置名稱的電量不足提示；連線期間每隔幾分鐘讀取一次，前提是 Windows 能取得電量（預設關閉；「橫幅」分頁，狀態提示，#7302）。\n"
         L"{BannerTime}可選擇橫幅停留多久：橫幅顯示時間，3 到 20 秒（預設 5 秒，與之前相同；「橫幅」分頁，#7302）。\n"
         L"{Language}動態島新增印尼文（Bahasa Indonesia）、波蘭文（Polski）、泰文（ไทย）和繁體中文（繁體中文），Windhawk 的設定頁面也一樣：在「一般」分頁中選擇，或跟隨 Windows。文字由 cslavioindo（#7560）、salackij-bit（#7632）、notactuallyoak（#7655）和 Parkerlu26（#7698）提供，清單中每種語言旁會顯示其 GitHub 名稱。\n"
         L"#改進\n"
         L"動態島最小化或只隱藏成時鐘時（橫條也是），Caps Lock、Num Lock 和鍵盤語言的泡泡會直接從線條或時鐘本身依其形狀長出來，而不是在下方另外顯示一個泡泡（#7520）。\n"
         L"{Theme}Neon 主題：文字更容易閱讀，Bahnschrift 稍微加寬、字距拉開，但仍比其他主題的字型窄。\n"
         L"{TrayListSize}系統匣圖示以網格或含名稱的清單開啟時，「開始捲動前可顯示的其他應用程式圖示數」會變暗，因為它不影響這些顯示方式；網格大小由「網格欄數」決定。\n"
         L"{ActionPages}在 Wi-Fi / 網路按鈕上按右鍵會開啟 Windows 的「網路和網際網路」設定，膠囊上其他控制中心按鈕也會開啟各自的頁面（藍牙、夜間光線、行動熱點、飛航模式、顯示、即時字幕、輔助功能）。需開啟「按右鍵開啟 Windows 設定頁」（預設關閉）。\n"
         L"{LyricsInTitle}在標題位置顯示歌詞：其選項和「標題寬度」現在會說明歌詞行使用標題的空間，所以較大的「標題寬度」可容納較長的歌詞行（#7330）。\n"
         L"#修正\n"
         L"在動態島上按下播放、暫停和下一首後，正在播放會立刻反映，即使應用程式較晚通知 Windows（#7627）。\n"
         L"從動態島開啟的面板在無邊框全螢幕遊戲上方，遊戲重新取得焦點時不會再自己關閉；它會保持開啟，直到你點選外面或移開滑鼠。\n"
         L"{UsageCpuTemp}處理器溫度不再顯示某些主機板回報的固定數值（例如一直是 17°）：只採用會變化的溫度，沒有的話就視為 Windows 未回報（#7685）。\n"
         L"Dock：開啟後稍晚才出現圖示的應用程式（例如合併工作列按鈕時的 Fortnite 或 SteelSeries GG），圖示不會再是空白：Dock 會再找一次（#7217）。\n"
         L"{TimerFill}橫條隱藏成線條時，計時器的填色也會顯示在橫條的線條上（和膠囊的線條一樣）。\n"
         L"時間格式跟隨 Windows（設為 12 小時制）時，新鬧鐘的 AM/PM 按鈕會顯示正確的值：之前即使點選切換成 PM 仍顯示 AM（#7764）。\n"
         L"{Tray}應用程式用兩種方式命名同一個系統匣圖示時（例如 SignalRGB），動態島上不會再顯示兩次（#7472）。\n"
         L"{OwnNotifications}開啟「由動態島處理通知」時，Windows 的橫幅不會再偶爾跑回來：之前動態島在重新啟動後（切換螢幕、從睡眠喚醒）、遊戲或全螢幕規則開啟勿擾模式時，或電腦重新啟動後，會放掉 Windows 的「勿擾模式」（#7046）。\n"
         L"{Glass}橫條隱藏後再出現時，玻璃效果不會再變成不透明：Windows 的模糊效果失敗一次時，玻璃會在片刻後恢復，而不是一直關閉到動態島重新啟動（#7718）。\n"
         L"{BannerMinimized}橫條隱藏成線條或帶時間的小膠囊時，通知橫幅現在從它下方直接落下，而不是隔一段距離、出現在橫條展開時的位置。"}},
};
constexpr int kReleaseNotesCount = (int)std::size(kReleaseNotes);
// The versions before those, newest first: What's new's last card, a button
// each that opens its notes on the mod's site (kEarlierNotesPage plus the
// version, see ControlPanel::NotesLines).
constexpr PCWSTR kEarlierVersions[] = {L"3.3.0", L"3.2.0", L"3.1.1", L"3.1.0",
                                       L"3.0.0", L"2.1.0", L"2.0.6", L"2.0.1",
                                       L"2.0.0"};
constexpr PCWSTR kEarlierNotesPage = L"https://island.caliberda.com.br/#news/";
// The language they show in there (a TextLanguage; -1: the island's own,
// as each time the page opens).
int g_notesLanguage = -1;

// The island's language for a Windows display language: English unless
// it's one of the island's (Chinese by its script: Simplified for China and
// Singapore, Traditional for Taiwan, Hong Kong and Macao).
TextLanguage TextLanguageOfLangId(LANGID id) {
    switch (PRIMARYLANGID(id)) {
        case LANG_PORTUGUESE:
            return TextLanguage::Portuguese;
        case LANG_CHINESE:
            switch (SUBLANGID(id)) {
                case SUBLANG_CHINESE_SIMPLIFIED:
                case SUBLANG_CHINESE_SINGAPORE:
                    return TextLanguage::Chinese;
                case SUBLANG_CHINESE_TRADITIONAL:
                case SUBLANG_CHINESE_HONGKONG:
                case SUBLANG_CHINESE_MACAU:
                    return TextLanguage::TraditionalChinese;
            }
            return TextLanguage::English;
        case LANG_GERMAN:
            return TextLanguage::German;
        case LANG_SPANISH:
            return TextLanguage::Spanish;
        case LANG_RUSSIAN:
            return TextLanguage::Russian;
        case LANG_JAPANESE:
            return TextLanguage::Japanese;
        case LANG_VIETNAMESE:
            return TextLanguage::Vietnamese;
        case LANG_FRENCH:
            return TextLanguage::French;
        case LANG_TURKISH:
            return TextLanguage::Turkish;
        case LANG_KOREAN:
            return TextLanguage::Korean;
        case LANG_INDONESIAN:
            return TextLanguage::Indonesian;
        case LANG_POLISH:
            return TextLanguage::Polish;
        case LANG_THAI:
            return TextLanguage::Thai;
    }
    return TextLanguage::English;
}

TextLanguage IslandTextLanguage() {
    if (g_textLanguage >= 1 && g_textLanguage <= kTextLanguages) {
        return (TextLanguage)(g_textLanguage - 1);
    }
    static const TextLanguage windows =
        TextLanguageOfLangId(GetUserDefaultUILanguage());
    return windows;
}

// The island's languages as locale names, in TextLanguage's order.
constexpr PCWSTR kTextLocales[kTextLanguages] = {
    L"en-US", L"pt-BR", L"zh-CN", L"de-DE", L"es-ES", L"ru-RU",
    L"ja-JP", L"vi-VN", L"fr-FR", L"tr-TR", L"ko-KR", L"id-ID",
    L"pl-PL", L"th-TH", L"zh-TW"};

// The names in dates (days, months, AM or PM) in the island's language when
// one is chosen; otherwise, and for the rest (24 hours, the week's first
// day, units), the Windows regional format.
PCWSTR DateLocale() {
    return g_textLanguage >= 1 && g_textLanguage <= kTextLanguages
               ? kTextLocales[g_textLanguage - 1]
               : LOCALE_NAME_USER_DEFAULT;
}

// A date as text in the dates' language (see DateLocale): `picture` or,
// without one, the format `flags` names (DATE_SHORTDATE...); its first letter
// a capital if asked. Empty if it can't be made.
std::wstring DateText(const SYSTEMTIME& date,
                      PCWSTR picture,
                      DWORD flags = 0,
                      bool capital = false) {
    WCHAR text[96] = L"";
    GetDateFormatEx(DateLocale(), flags, &date, picture, text,
                    ARRAYSIZE(text), nullptr);
    if (capital && text[0]) {
        text[0] = towupper(text[0]);
    }
    return text;
}

// The language the island's texts are written in, as a locale name: their
// capitals follow it, not the regional format (an English island on a
// Turkish Windows writes SIGN OUT, a Turkish island writes its dotted I).
PCWSTR TextLocale() {
    return kTextLocales[(int)IslandTextLanguage()];
}

// The day and the month in the order the dates' language writes them
// ("October 18", "18 de outubro" without its words, "10月18日"), with the
// month's name short or whole.
std::wstring MonthDayPicture(bool shortMonth) {
    std::wstring kept;
    WCHAR pattern[64];
    if (GetLocaleInfoEx(DateLocale(), LOCALE_SMONTHDAY, pattern,
                        ARRAYSIZE(pattern))) {
        bool quoted = false;
        for (PCWSTR c = pattern; *c; c++) {
            if (*c == L'\'') {
                quoted = !quoted;
            } else if (!quoted &&
                       (*c != L' ' || (!kept.empty() && kept.back() != L' '))) {
                kept += *c;
            }
        }
        while (!kept.empty() && kept.back() == L' ') {
            kept.pop_back();
        }
    }
    if (kept.find(L'd') == std::wstring::npos ||
        kept.find(L'M') == std::wstring::npos) {
        return shortMonth ? L"d MMM" : L"d MMMM";
    }
    if (const size_t month = kept.find(L"MMMM");
        shortMonth && month != std::wstring::npos) {
        kept.erase(month, 1);
    }
    return kept;
}

// A text of a language's table and its English one (pointers into the
// table's string, see kChineseTexts).
struct TextEntry {
    PCWSTR english;
    PCWSTR text;
};

// A table's string split into its entries.
std::vector<TextEntry> UnpackTexts(PCWSTR packed) {
    std::vector<TextEntry> entries;
    while (*packed) {
        const PCWSTR english = packed;
        packed += wcslen(packed) + 1;
        entries.push_back({english, packed});
        packed += wcslen(packed) + 1;
    }
    return entries;
}

// The packed table of each language (see kChineseTexts), in TextLanguage's
// order; none for English and Portuguese, whose texts are in the code.
constexpr PCWSTR kTextTables[] = {
    nullptr,          nullptr,           kChineseTexts,    kGermanTexts,
    kSpanishTexts,    kRussianTexts,     kJapaneseTexts,   kVietnameseTexts,
    kFrenchTexts,     kTurkishTexts,     kKoreanTexts,     kIndonesianTexts,
    kPolishTexts,     kThaiTexts,        kTraditionalChineseTexts};
static_assert(std::size(kTextTables) ==
                  (size_t)TextLanguage::TraditionalChinese + 1,
              "a table for each language");

// A language's table split, once, the first time it's asked for (also if two
// threads ask together).
struct TextTable {
    INIT_ONCE once = INIT_ONCE_STATIC_INIT;
    std::vector<TextEntry> entries;
};
[[clang::no_destroy]] TextTable g_textTables[std::size(kTextTables)];

BOOL CALLBACK UnpackTextTable(PINIT_ONCE, PVOID parameter, PVOID*) {
    TextTable* table = (TextTable*)parameter;
    table->entries = UnpackTexts(kTextTables[table - g_textTables]);
    return TRUE;
}

// The entries of a language's table, split once (sorted by the English
// text); none for English and Portuguese.
const std::vector<TextEntry>& TextEntriesOf(TextLanguage language) {
    const size_t index = (size_t)language;
    if (index >= std::size(kTextTables) || !kTextTables[index]) {
        [[clang::no_destroy]] static const std::vector<TextEntry> none;
        return none;
    }
    TextTable& table = g_textTables[index];
    InitOnceExecuteOnce(&table.once, UnpackTextTable, &table, nullptr);
    return table.entries;
}

// `english`'s text in a language's table, or `english` without one there.
PCWSTR TableText(TextLanguage language, PCWSTR english) {
    const auto& entries = TextEntriesOf(language);
    const auto it = std::lower_bound(
        entries.begin(), entries.end(), english,
        [](const TextEntry& entry, PCWSTR text) {
            return wcscmp(entry.english, text) < 0;
        });
    return it != entries.end() && wcscmp(it->english, english) == 0
               ? it->text
               : english;
}

// The island's own texts, in English, Portuguese or one of the other
// languages' tables (a text without its translation stays in English).
PCWSTR Tr(PCWSTR english, PCWSTR portuguese) {
    const TextLanguage language = IslandTextLanguage();
    return language == TextLanguage::Portuguese
               ? portuguese
               : TableText(language, english);
}

// The English name and the code of each language, in TextLanguage's order
// (for the file to translate, see TranslationJson).
constexpr PCWSTR kTextLanguageNames[kTextLanguages] = {
    L"English",  L"Portuguese", L"Chinese", L"German",
    L"Spanish",  L"Russian",    L"Japanese", L"Vietnamese",
    L"French",   L"Turkish",    L"Korean",   L"Indonesian",
    L"Polish",   L"Thai",       L"Chinese (Traditional)"};
constexpr PCWSTR kTextLanguageCodes[kTextLanguages] = {
    L"en", L"pt", L"zh", L"de", L"es", L"ru", L"ja", L"vi",
    L"fr", L"tr", L"ko", L"id", L"pl", L"th", L"zh-TW"};

// Who reviewed or translated a language's texts (their GitHub name), said
// with the choice of language and beside it in the languages' lists. A
// language is added here once it has someone.
struct TextTranslator {
    TextLanguage language;
    PCWSTR github;
};
constexpr TextTranslator kTextTranslators[] = {
    {TextLanguage::Vietnamese, L"caotu2k5"},
    {TextLanguage::French, L"11ethann11"},
    {TextLanguage::Indonesian, L"cslavioindo"},
    {TextLanguage::Polish, L"salackij-bit"},
    {TextLanguage::Thai, L"notactuallyoak"},
    {TextLanguage::TraditionalChinese, L"Parkerlu26"},
};

// The GitHub name of whoever reviewed a language, or none.
PCWSTR TranslatorOf(TextLanguage language) {
    for (const auto& translator : kTextTranslators) {
        if (translator.language == language) {
            return translator.github;
        }
    }
    return nullptr;
}

// `english`'s text in the table of a language, or none: English and
// Portuguese have no table (their texts are in the code), and a text not
// translated yet isn't in one.
PCWSTR TableTextOf(TextLanguage language, PCWSTR english) {
    // (A text missing from the table comes back as it was given.)
    const PCWSTR text = TableText(language, english);
    return text == english ? nullptr : text;
}

// A text as a JSON string.
void AppendJsonString(std::wstring& json, PCWSTR text) {
    json += L'"';
    for (PCWSTR c = text; *c; c++) {
        switch (*c) {
            case L'"':
                json += L"\\\"";
                break;
            case L'\\':
                json += L"\\\\";
                break;
            case L'\n':
                json += L"\\n";
                break;
            case L'\r':
                json += L"\\r";
                break;
            case L'\t':
                json += L"\\t";
                break;
            default:
                if (*c < 0x20) {
                    WCHAR code[8];
                    swprintf_s(code, L"\\u%04x", (unsigned)*c);
                    json += code;
                } else {
                    json += *c;
                }
        }
    }
    json += L'"';
}

// The file a volunteer translates, or reviews: every text of the island is
// a key of "island", its value empty, or (with the island in another
// language than English) the text it shows now. Like the kit the
// maintainer uses (translations\export_translation.py), but without
// Windhawk's settings page (its texts aren't known while the mod runs) and
// the mod's name, which are added by hand.
std::wstring TranslationJson(TextLanguage language) {
    const bool english = language == TextLanguage::English;
    const std::wstring name =
        english ? L"<language>" : kTextLanguageNames[(int)language];
    std::wstring how;
    if (english) {
        how = L"Mac Island & Dock texts to translate: write the language's "
              L"name in \"language\", then each translation in the quotes "
              L"after its English text (the text on the left stays in "
              L"English). ";
    } else {
        how = L"Mac Island & Dock texts in " + name +
              L" as they are now: check each one, fix what is wrong and fill "
              L"what is empty. ";
    }
    if (language == TextLanguage::Portuguese) {
        how += L"The Portuguese texts are in the code, so they are not "
               L"filled here. ";
    }
    how += L"Keep the placeholders as they are (%d, %s, %ls and a {Name} at "
           L"the start of a text) and the line breaks (\\n). Short is "
           L"better: most texts sit on one line of a small panel. Leave a "
           L"text empty if you are not sure; it then shows in English. Not "
           L"here: the texts of Windhawk's settings page (the mod's name, "
           L"description and options), which the maintainer adds by hand. "
           L"Send the file in a new issue titled \"[Mac Island & Dock] " +
           name +
           L" translation\" at https://github.com/ramensoftware/"
           L"windhawk-mods/issues. Thank you!";
    std::wstring json = L"{\n  \"_how_to\": ";
    AppendJsonString(json, how.c_str());
    json += L",\n  \"language\": ";
    AppendJsonString(json, english ? L"" : name.c_str());
    json += L",\n  \"island\": {";
    bool first = true;
    for (const auto& entry : TextEntriesOf(TextLanguage::German)) {
        json += first ? L"\n    " : L",\n    ";
        first = false;
        AppendJsonString(json, entry.english);
        json += L": ";
        const PCWSTR text = TableTextOf(language, entry.english);
        AppendJsonString(json, text ? text : L"");
    }
    json += L"\n  }\n}\n";
    return json;
}

// Presses keys together (a shortcut), then lets them go in reverse order
// (Windows+A opens Windows' quick settings, Windows+N its notifications).
void PressKeys(std::initializer_list<WORD> keys) {
    std::vector<INPUT> inputs;
    for (WORD key : keys) {
        INPUT input{INPUT_KEYBOARD};
        input.ki.wVk = key;
        inputs.push_back(input);
    }
    for (auto it = std::rbegin(keys); it != std::rend(keys); ++it) {
        INPUT input{INPUT_KEYBOARD};
        input.ki.wVk = *it;
        input.ki.dwFlags = KEYEVENTF_KEYUP;
        inputs.push_back(input);
    }
    SendInput((UINT)inputs.size(), inputs.data(), sizeof(INPUT));
}

////////////////////////////////////////////////////////////////////////////////
// Night light. Windows has no API for it: it keeps its state in the registry
// (CloudStore) as a small binary record, and applies a new record written there,
// which is how scripts and tools switch it. The record is checked strictly
// before changing anything; if it doesn't look as expected, the mod leaves it
// alone and the control center shows the tile as unavailable. There's a record
// for the whole account and, on newer builds, one per device; both are kept the
// same.
//
// The record: 43 42 01 00 0A 02 01 00 2A 06 <time, varint> 2A 2B 0E <length>
// then the state, 43 42 01 00 [10 00 when on] ..., then 00 00 00 (00).

constexpr WCHAR kCloudStoreKey[] =
    L"Software\\Microsoft\\Windows\\CurrentVersion\\CloudStore\\Store\\"
    L"DefaultAccount\\Current";
constexpr WCHAR kNightLightState[] =
    L"windows.data.bluelightreduction.bluelightreductionstate";

struct NightLightRecord {
    // The value's key, under kCloudStoreKey.
    std::wstring key;
    std::vector<BYTE> data;
    size_t stampAt = 0;
    size_t stampLength = 0;
    size_t lengthAt = 0;
    bool on = false;
};

bool ParseNightLight(NightLightRecord& record) {
    static const BYTE kHeader[] = {0x43, 0x42, 0x01, 0x00, 0x0A,
                                   0x02, 0x01, 0x00, 0x2A, 0x06};
    static const BYTE kState[] = {0x43, 0x42, 0x01, 0x00};
    const auto& d = record.data;
    if (d.size() < 30 || memcmp(d.data(), kHeader, sizeof(kHeader)) != 0) {
        return false;
    }
    size_t i = sizeof(kHeader);
    record.stampAt = i;
    while (i < d.size() && (d[i] & 0x80) && i - record.stampAt < 9) {
        i++;
    }
    if (i >= d.size() || (d[i] & 0x80)) {
        return false;
    }
    i++;
    record.stampLength = i - record.stampAt;
    if (i + 4 > d.size() || d[i] != 0x2A || d[i + 1] != 0x2B ||
        d[i + 2] != 0x0E) {
        return false;
    }
    record.lengthAt = i + 3;
    const size_t state = record.lengthAt + 1;
    if (state + d[record.lengthAt] > d.size() || d[record.lengthAt] < 6 ||
        memcmp(&d[state], kState, sizeof(kState)) != 0) {
        return false;
    }
    record.on = d[state + 4] == 0x10 && d[state + 5] == 0x00;
    return true;
}

// The names of the keys under the CloudStore's (each "<scope>$<name>"), as
// they're listed; none when it can't be opened.
std::vector<std::wstring> CloudStoreKeys() {
    std::vector<std::wstring> keys;
    HKEY store;
    if (RegOpenKeyEx(HKEY_CURRENT_USER, kCloudStoreKey, 0, KEY_READ,
                     &store) != ERROR_SUCCESS) {
        return keys;
    }
    WCHAR name[256];
    for (DWORD index = 0;; index++) {
        DWORD length = ARRAYSIZE(name);
        if (RegEnumKeyEx(store, index, name, &length, nullptr, nullptr,
                         nullptr, nullptr) != ERROR_SUCCESS) {
            break;
        }
        keys.emplace_back(name, length);
    }
    RegCloseKey(store);
    return keys;
}

// The records there are, read and checked.
std::vector<NightLightRecord> ReadNightLightRecords() {
    std::vector<NightLightRecord> records;
    const std::wstring_view state{kNightLightState};
    for (const std::wstring& name : CloudStoreKeys()) {
        // "<scope>$windows...state" or "<device>$windows...stateperdevice".
        const std::wstring_view key{name};
        const size_t dollar = key.find(L'$');
        if (dollar == std::wstring_view::npos) {
            continue;
        }
        const std::wstring_view value = key.substr(dollar + 1);
        if (value != state && value != std::wstring(state) + L"perdevice") {
            continue;
        }
        NightLightRecord record;
        record.key = std::wstring(key) + L"\\" + std::wstring(value);
        const std::wstring path =
            std::wstring(kCloudStoreKey) + L"\\" + record.key;
        DWORD size = 0;
        if (RegGetValue(HKEY_CURRENT_USER, path.c_str(), L"Data",
                        RRF_RT_REG_BINARY, nullptr, nullptr,
                        &size) != ERROR_SUCCESS ||
            size == 0 || size > 4096) {
            continue;
        }
        record.data.resize(size);
        if (RegGetValue(HKEY_CURRENT_USER, path.c_str(), L"Data",
                        RRF_RT_REG_BINARY, nullptr, record.data.data(),
                        &size) == ERROR_SUCCESS &&
            ParseNightLight(record)) {
            record.data.resize(size);
            records.push_back(std::move(record));
        }
    }
    return records;
}

// 1 on, 0 off, -1 unknown (no record, or not as expected).
int GetNightLight() {
    const auto records = ReadNightLightRecords();
    if (records.empty()) {
        return -1;
    }
    // The device's own record wins.
    for (const auto& record : records) {
        if (record.key.find(L"perdevice") != std::wstring::npos) {
            return record.on;
        }
    }
    return records[0].on;
}

// A time in Unix seconds.
long long UnixSeconds(const FILETIME& time) {
    return (long long)(((((ULONGLONG)time.dwHighDateTime << 32) |
                         time.dwLowDateTime) -
                        116444736000000000ULL) /
                       10000000);
}

long long UnixNow() {
    FILETIME now;
    GetSystemTimeAsFileTime(&now);
    return UnixSeconds(now);
}

// A path with its environment variables (empty if one isn't set).
std::wstring ExpandedPath(PCWSTR path) {
    WCHAR expanded[MAX_PATH];
    const DWORD length = ExpandEnvironmentStrings(path, expanded, MAX_PATH);
    if (length == 0 || length > MAX_PATH || wcschr(expanded, L'%')) {
        return {};
    }
    return expanded;
}

bool SetNightLight(bool on) {
    auto records = ReadNightLightRecords();
    bool changed = false;
    // Now, in seconds since 1970. Windows only applies a record whose stamp
    // is newer than the one it has: a second change within the same second
    // (a quick second click) gets the next second.
    const ULONGLONG now = (ULONGLONG)UnixNow();

    for (auto& record : records) {
        auto& d = record.data;
        ULONGLONG before = 0;
        for (size_t i = 0; i < record.stampLength && i < 9; i++) {
            before |= (ULONGLONG)(d[record.stampAt + i] & 0x7F) << (7 * i);
        }
        // As a varint.
        ULONGLONG value = std::max(now, before + 1);
        std::vector<BYTE> stamp;
        do {
            BYTE byte = value & 0x7F;
            value >>= 7;
            stamp.push_back(value ? byte | 0x80 : byte);
        } while (value);
        const size_t state = record.lengthAt + 1;
        if (on && !record.on) {
            d.insert(d.begin() + state + 4, {0x10, 0x00});
            d[record.lengthAt] += 2;
        } else if (!on && record.on) {
            d.erase(d.begin() + state + 4, d.begin() + state + 6);
            d[record.lengthAt] -= 2;
        }
        d.erase(d.begin() + record.stampAt,
                d.begin() + record.stampAt + record.stampLength);
        d.insert(d.begin() + record.stampAt, stamp.begin(), stamp.end());
        // Checked again before it's written.
        NightLightRecord check{record.key, d};
        if (!ParseNightLight(check) || check.on != on) {
            continue;
        }
        const std::wstring path =
            std::wstring(kCloudStoreKey) + L"\\" + record.key;
        if (RegSetKeyValue(HKEY_CURRENT_USER, path.c_str(), L"Data",
                           REG_BINARY, d.data(),
                           (DWORD)d.size()) == ERROR_SUCCESS) {
            changed = true;
        }
    }
    return changed;
}

// Whether Windows made its Night light settings record (its strength and
// schedule, made once Night light is set up in Settings): before that, a
// state written here may not be applied.
bool NightLightSetUp() {
    for (const std::wstring& name : CloudStoreKeys()) {
        const std::wstring_view key{name};
        if (key.ends_with(L"$windows.data.bluelightreduction.settings") ||
            key.ends_with(L"$windows.data.bluelightreduction."
                          L"settingsperdevice")) {
            return true;
        }
    }
    return false;
}

////////////////////////////////////////////////////////////////////////////////
// The monitors' brightness, over DDC/CI (documented, dxva2; a laptop's own
// screen through WMI, see BuiltInScreen). Each call talks to the monitor and
// takes tens of milliseconds, so they run on threads of their own (see
// ControlPanel).

// Whether the external monitors are asked over DDC/CI at all
// (islandExternalBrightness). Some docks and MST hubs make a monitor flicker,
// or reset, at every call, so it can be turned off: nothing goes over the
// cable then (see ForEachPhysicalMonitor). The brightness threads read it, so
// it's an atomic the option's setter and LoadSettings write, like
// g_bannerWhenMinimized.
std::atomic<bool> g_externalBrightness{true};

// Some monitors, docks or hubs make Windows itself stop (a blue screen in
// win32kfull's DdcciGetVCPFeature, #6966) while they answer a DDC/CI call.
// The mod can't fix that, but it can stop asking: the calls go one at a time
// (g_ddcLock, see DdcCall), each with a mark on the disk while it runs,
// written through (see DdcMark). A mark found from an earlier start of
// Windows means it stopped during a call: DDC/CI is turned off, with a
// notice (see CheckDdcCrash).
SRWLOCK g_ddcLock = SRWLOCK_INIT;
bool g_ddcCrashNotice = false;
// Kept ("ddcCrashed") once Windows stopped during a call: the option stays
// off whatever a profile, an app's profile or a backup put back holds (each
// has its own copy of it), until the user turns it on in the settings (see
// SetIslandPref).
std::atomic<bool> g_ddcCrashed{false};
// Set as Windows ends the session: no call starts then (see WM_ENDSESSION).
std::atomic<bool> g_ddcSessionEnding{false};

