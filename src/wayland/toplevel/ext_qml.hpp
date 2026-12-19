#pragma once

#include <qhash.h>
#include <qobject.h>
#include <qqmlintegration.h>
#include <qstring.h>
#include <qtmetamacros.h>

#include "../../core/doc.hpp"
#include "../../core/model.hpp"

namespace qs::wayland::toplevel {

namespace ext {
class ToplevelHandle;
} // namespace ext

///! Window from another application, from ext-foreign-toplevel-list.
/// A window/toplevel from another application, retrievable from the @@ForeignToplevelList.
///
/// It can be captured with @@ScreencopyView.
///
/// > [!NOTE] This is not the same object as a @@Toplevel, which comes from a different protocol,
/// > even if both represent the same window. The two can't be matched reliably.
class ForeignToplevel: public QObject {
	Q_OBJECT;
	/// A string identifying this window, unique among all windows of the session and never reused.
	///
	/// It is the same for all clients, so other programs can use it to refer to this window,
	/// such as xdg-desktop-portal-wlr's window picker (`Window: <title> (<identifier>)`).
	Q_PROPERTY(QString identifier READ identifier CONSTANT);
	Q_PROPERTY(QString appId READ appId NOTIFY appIdChanged);
	Q_PROPERTY(QString title READ title NOTIFY titleChanged);
	QML_ELEMENT;
	QML_UNCREATABLE("ForeignToplevels must be acquired from the ForeignToplevelList.");

public:
	explicit ForeignToplevel(ext::ToplevelHandle* handle, QObject* parent);

	[[nodiscard]] QString identifier() const;
	[[nodiscard]] QString appId() const;
	[[nodiscard]] QString title() const;

	[[nodiscard]] ext::ToplevelHandle* implHandle() const { return this->handle; }

signals:
	/// The window was closed. The object is destroyed right after this signal.
	void closed();
	void appIdChanged();
	void titleChanged();

private slots:
	void onClosed();

private:
	ext::ToplevelHandle* handle;
};

class ForeignToplevelManager: public QObject {
	Q_OBJECT;

public:
	[[nodiscard]] ObjectModel<ForeignToplevel>* toplevels() { return &this->mToplevels; }
	[[nodiscard]] ForeignToplevel* byIdentifier(const QString& identifier) const;

	static ForeignToplevelManager* instance();

private slots:
	void onToplevelReady(ext::ToplevelHandle* handle);
	void onToplevelClosed();

private:
	explicit ForeignToplevelManager();

	ObjectModel<ForeignToplevel> mToplevels {this};
	QHash<QString, ForeignToplevel*> mByIdentifier;
};

///! Exposes a list of ForeignToplevels.
/// Exposes a list of windows from other applications as @@ForeignToplevel$s via the
/// [ext-foreign-toplevel-list-v1](https://wayland.app/protocols/ext-foreign-toplevel-list-v1)
/// wayland protocol.
///
/// The protocol is only bound once this type is used. The windows that already exist are
/// added shortly after that, not immediately.
///
/// Unlike @@ToplevelManager, windows can't be activated, closed or resized from here,
/// but they can be captured with @@ScreencopyView on compositors that support
/// `ext-image-copy-capture-v1`, such as sway.
class ForeignToplevelListQml: public QObject {
	Q_OBJECT;
	// clang-format off
	/// All toplevel windows exposed by the compositor.
	QSDOC_TYPE_OVERRIDE(ObjectModel<qs::wayland::toplevel::ForeignToplevel>*);
	Q_PROPERTY(UntypedObjectModel* toplevels READ toplevels CONSTANT);
	// clang-format on
	QML_NAMED_ELEMENT(ForeignToplevelList);
	QML_SINGLETON;

public:
	explicit ForeignToplevelListQml(QObject* parent = nullptr);

	[[nodiscard]] static ObjectModel<ForeignToplevel>* toplevels();

	/// The window with the given @@ForeignToplevel.identifier, or null if there is none (yet).
	///
	/// As this isn't reevaluated in bindings when windows are added, a binding that should update
	/// can look the window up in @@toplevels instead:
	/// ```qml
	/// ForeignToplevelList.toplevels.values.find(t => t.identifier === id) ?? null
	/// ```
	Q_INVOKABLE static qs::wayland::toplevel::ForeignToplevel*
	byIdentifier(const QString& identifier);
};

} // namespace qs::wayland::toplevel
