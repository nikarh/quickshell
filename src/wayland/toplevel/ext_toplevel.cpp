#include "ext_toplevel.hpp"

#include <qlogging.h>
#include <qloggingcategory.h>
#include <qobject.h>
#include <qtmetamacros.h>
#include <qwaylandclientextension.h>

#include "../../core/logcat.hpp"
#include "qwayland-ext-foreign-toplevel-list-v1.h"
#include "wayland-ext-foreign-toplevel-list-v1-client-protocol.h"

namespace qs::wayland::toplevel::ext {

QS_LOGGING_CATEGORY(logExtToplevel, "quickshell.wayland.extToplevel", QtWarningMsg);

ToplevelList::ToplevelList(): QWaylandClientExtensionTemplate(1) {
	QObject::connect(
	    this,
	    &QWaylandClientExtension::activeChanged,
	    this,
	    &ToplevelList::onActiveChanged
	);

	this->initialize();

	if (!this->isActive()) {
		qCWarning(
		    logExtToplevel
		) << "The compositor does not support ext-foreign-toplevel-list-v1. No windows will be "
		     "listed in ForeignToplevelList.";
	}
}

ToplevelList* ToplevelList::instance() {
	static auto* instance = new ToplevelList(); // NOLINT
	return instance;
}

void ToplevelList::ext_foreign_toplevel_list_v1_toplevel(
    ::ext_foreign_toplevel_handle_v1* toplevel
) {
	auto* handle = new ToplevelHandle();
	QObject::connect(handle, &ToplevelHandle::closed, this, &ToplevelList::onToplevelClosed);
	QObject::connect(handle, &ToplevelHandle::ready, this, &ToplevelList::onToplevelReady);

	qCDebug(logExtToplevel) << "Toplevel handle created" << handle;
	this->mToplevels.push_back(handle);

	// Not done in constructor as a close could technically be picked up immediately on init,
	// making touching the handle a UAF.
	handle->init(toplevel);
}

void ToplevelList::ext_foreign_toplevel_list_v1_finished() {
	// No new toplevels will be sent. The existing handles stay valid until they are closed.
	qCDebug(logExtToplevel) << "Toplevel list finished";
	this->destroy();
}

void ToplevelList::onActiveChanged() {
	if (this->isActive()) return;

	// The global is gone. If it comes back, the list is bound again and every toplevel
	// is sent with a new handle, so the current ones must not be kept around.
	qCInfo(logExtToplevel) << "ext-foreign-toplevel-list-v1 global removed, closing all toplevels";
	this->closeAll();
	if (this->object()) this->destroy();
}

void ToplevelList::closeAll() {
	auto toplevels = this->mToplevels;
	for (auto* handle: toplevels) {
		handle->close();
	}
}

void ToplevelList::onToplevelReady() {
	auto* handle = qobject_cast<ToplevelHandle*>(this->sender());
	this->mReadyToplevels.push_back(handle);
	emit this->toplevelReady(handle);
}

void ToplevelList::onToplevelClosed() {
	auto* handle = qobject_cast<ToplevelHandle*>(this->sender());
	this->mReadyToplevels.removeOne(handle);
	this->mToplevels.removeOne(handle);
}

ToplevelHandle::~ToplevelHandle() {
	if (this->object()) this->destroy();
}

void ToplevelHandle::close() {
	if (this->object()) this->destroy();
	emit this->closed();
	delete this;
}

void ToplevelHandle::ext_foreign_toplevel_handle_v1_closed() {
	qCDebug(logExtToplevel) << this << "closed";
	this->close();
}

void ToplevelHandle::ext_foreign_toplevel_handle_v1_done() {
	qCDebug(logExtToplevel) << this << "got done";

	if (this->pendingAppId != this->mAppId) {
		this->mAppId = this->pendingAppId;
		if (this->isReady) emit this->appIdChanged();
	}

	if (this->pendingTitle != this->mTitle) {
		this->mTitle = this->pendingTitle;
		if (this->isReady) emit this->titleChanged();
	}

	if (!this->isReady) {
		this->isReady = true;
		emit this->ready();
	}
}

void ToplevelHandle::ext_foreign_toplevel_handle_v1_title(const QString& title) {
	qCDebug(logExtToplevel) << this << "got title" << title;
	this->pendingTitle = title;
}

void ToplevelHandle::ext_foreign_toplevel_handle_v1_app_id(const QString& appId) {
	qCDebug(logExtToplevel) << this << "got appid" << appId;
	this->pendingAppId = appId;
}

void ToplevelHandle::ext_foreign_toplevel_handle_v1_identifier(const QString& identifier) {
	qCDebug(logExtToplevel) << this << "got identifier" << identifier;
	this->mIdentifier = identifier;
}

} // namespace qs::wayland::toplevel::ext
