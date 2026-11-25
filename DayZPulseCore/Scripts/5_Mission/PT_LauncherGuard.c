// ============================================================================
//  PlayerTracker - проверка входа через клиентский лаунчер.
//
//  Панель пишет файл активных «меток» ($profile:DayZPulseCore/launcher_tickets.json):
//  их выдаёт лаунчер при запуске игры. Если PT_Config.REQUIRE_LAUNCHER включён,
//  мод при входе сверяет метку для игрока и кикает тех, у кого её нет.
//
//  ВАЖНО: это фильтр, а не запрет на уровне протокола DayZ. Случайный заход
//  «руками» отсекается, но подделать метку теоретически можно.
// ============================================================================

// Файл меток: { "updated": <unix>, "tickets": [ { "key": "...", "name": "..." } ] }
class PT_TicketsData
{
	ref array<ref PT_TicketEntry> tickets;

	void PT_TicketsData()
	{
		tickets = new array<ref PT_TicketEntry>();
	}
}

class PT_TicketEntry
{
	string key;
	string name;
}

class PT_LauncherGuard
{
	// Кэш меток: файл перечитываем не чаще, чем раз в LAUNCHER_TICKET_MS.
	protected static ref array<string> s_Keys;
	protected static int s_LoadedAt;

	protected static const int LAUNCHER_TICKET_MS = 3000;

	// Проверяет, пускать ли игрока. Возвращает true, если вход разрешён.
	static bool Allow(PlayerIdentity identity)
	{
		if (!PT_Config.REQUIRE_LAUNCHER)
			return true;

		if (!identity)
			return true;

		string id = identity.GetId();
		string plain = identity.GetPlainId();

		Refresh();

		if (Has(id) || Has(plain))
			return true;

		// Метка не найдена — сообщаем игроку и кикаем.
		KickNoLauncher(identity);
		return false;
	}

	// Перечитывает файл меток, если он изменился или кэш устарел.
	protected static void Refresh()
	{
		if (!s_Keys)
			s_Keys = new array<string>();

		int now = GetGame().GetTime();

		if ((now - s_LoadedAt) < LAUNCHER_TICKET_MS && s_LoadedAt != 0)
			return;

		s_LoadedAt = now;

		if (!FileExist(PT_Config.TICKET_FILE))
		{
			s_Keys.Clear();
			return;
		}

		PT_TicketsData data = new PT_TicketsData();
		string err;
		JsonFileLoader<PT_TicketsData>.LoadFile(PT_Config.TICKET_FILE, data, err);

		if (err != "")
		{
			Print("[DayZPulseCore] launcher_tickets.json: " + err);
			return;
		}

		s_Keys.Clear();

		if (!data.tickets)
			return;

		foreach (PT_TicketEntry entry : data.tickets)
		{
			if (entry && entry.key != "")
				s_Keys.Insert(entry.key);
		}
	}

	protected static bool Has(string key)
	{
		if (key == "" || !s_Keys)
			return false;

		return s_Keys.Find(key) >= 0;
	}

	protected static void KickNoLauncher(PlayerIdentity identity)
	{
		string url = PT_Config.LAUNCHER_URL;
		string message = "Вход на сервер только через лаунчер.";

		if (url != "")
			message = message + " Скачать: " + url;

		Print("[DayZPulseCore] Отклонён вход без лаунчера: " + identity.GetName()
			+ " id=" + identity.GetId());

		GetGame().DisconnectPlayer(identity);
	}
}
