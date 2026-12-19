#pragma once

#include <qhash.h>
#include <qloggingcategory.h>
#include <qobject.h>
#include <qstring.h>
#include <qtmetamacros.h>
#include <qvector.h>
#include <qwayland-ext-foreign-toplevel-list-v1.h>
#include <qwaylandclientextension.h>

#include "../../core/logcat.hpp"

namespace qs::wayland::toplevel::ext {

QS_DECLARE_LOGGING_CATEGORY(logExtToplevel);

class ToplevelHandle
    : public QObject
    , public QtWayland::ext_foreign_toplevel_handle_v1 {
	Q_OBJECT;

public:
	ToplevelHandle() = default;
	~ToplevelHandle() override;
	Q_DISABLE_COPY_MOVE(ToplevelHandle);

	[[nodiscard]] QString identifier() const { return this->mIdentifier; }
	[[nodiscard]] QString appId() const { return this->mAppId; }
	[[nodiscard]] QString title() const { return this->mTitle; }

	// Emits closed and deletes the handle. Used when the list goes away.
	void close();

signals:
	// sent after the first done event.
	void ready();
	// sent right before delete this.
	void closed();

	void appIdChanged();
	void titleChanged();

private:
	void ext_foreign_toplevel_handle_v1_closed() override;
	void ext_foreign_toplevel_handle_v1_done() override;
	void ext_foreign_toplevel_handle_v1_title(const QString& title) override;
	void ext_foreign_toplevel_handle_v1_app_id(const QString& appId) override;
	void ext_foreign_toplevel_handle_v1_identifier(const QString& identifier) override;

	bool isReady = false;
	QString mIdentifier;
	QString mAppId;
	QString mTitle;
	QString pendingAppId;
	QString pendingTitle;
};

class ToplevelList
    : public QWaylandClientExtensionTemplate<ToplevelList>
    , public QtWayland::ext_foreign_toplevel_list_v1 {
	Q_OBJECT;

public:
	[[nodiscard]] const QVector<ToplevelHandle*>& readyToplevels() const {
		return this->mReadyToplevels;
	}

	static ToplevelList* instance();

signals:
	void toplevelReady(ToplevelHandle* toplevel);

protected:
	explicit ToplevelList();

	void ext_foreign_toplevel_list_v1_toplevel(::ext_foreign_toplevel_handle_v1* toplevel) override;
	void ext_foreign_toplevel_list_v1_finished() override;

private slots:
	void onActiveChanged();
	void onToplevelReady();
	void onToplevelClosed();

private:
	void closeAll();

	QVector<ToplevelHandle*> mToplevels;
	QVector<ToplevelHandle*> mReadyToplevels;
};

} // namespace qs::wayland::toplevel::ext
