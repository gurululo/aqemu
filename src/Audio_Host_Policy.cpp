#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QString>

// Whether the running host can actually use a QEMU audio backend.
// Kept in its own translation unit so lightweight test targets can link it
// without pulling in all of Utils.cpp (which depends on Qt Widgets).
bool AQ_Audio_Host_Can_Use( const QString &driver )
{
	const QString d = driver.trimmed().toLower();
#if defined(Q_OS_WIN)
	// These are Linux (or other-OS) host drivers. The Windows qemu-system
	// rejects them. WSL is a separate Linux process and does not use this check.
	if( d == QLatin1String( "alsa" ) || d == QLatin1String( "oss" )
	    || d == QLatin1String( "pa" ) || d == QLatin1String( "pipewire" )
	    || d == QLatin1String( "jack" ) || d == QLatin1String( "sndio" )
	    || d == QLatin1String( "coreaudio" ) )
		return false;
	// This QEMU's DirectSound backend access-violates on Windows ARM
	// (exit 0xC0000005). SDL is compiled out of the Store package.
#if defined(_M_ARM64) || defined(__aarch64__)
	if( d == QLatin1String( "dsound" ) || d == QLatin1String( "sdl" ) )
		return false;
#endif
	return true;
#elif defined(Q_OS_DARWIN)
	Q_UNUSED( d );
	return true;
#else
	const QString runtime = QString::fromLocal8Bit( qgetenv( "XDG_RUNTIME_DIR" ) );
	if( d == QLatin1String( "pa" ) )
	{
		// pactl on PATH is not a running server. QEMU fails if the socket is down.
		return ! runtime.isEmpty() && QFile::exists( runtime + QStringLiteral( "/pulse/native" ) );
	}
	if( d == QLatin1String( "pipewire" ) )
	{
		// Compiled into QEMU is not enough. This is the error "can't load
		// config client.conf" followed by "Could not create PipeWire context".
		const QString home = QDir::homePath();
		const bool conf = QFile::exists( QStringLiteral( "/usr/share/pipewire/client.conf" ) )
			|| QFile::exists( QStringLiteral( "/etc/pipewire/client.conf" ) )
			|| QFile::exists( home + QStringLiteral( "/.config/pipewire/client.conf" ) );
		const bool sock = ! runtime.isEmpty()
			&& QFile::exists( runtime + QStringLiteral( "/pipewire-0" ) );
		return conf && sock;
	}
	if( d == QLatin1String( "alsa" ) )
		return QDir( QStringLiteral( "/dev/snd" ) ).exists()
			|| ! QStandardPaths::findExecutable( QStringLiteral( "aplay" ) ).isEmpty();
	if( d == QLatin1String( "oss" ) )
		return QFile::exists( QStringLiteral( "/dev/dsp" ) );
	return true;
#endif
}
