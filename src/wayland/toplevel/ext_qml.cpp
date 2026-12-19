#include "ext_qml.hpp"

#include <qobject.h>
#include <qstring.h>
#include <qtmetamacros.h>

#include "../../core/model.hpp"
#include "ext_toplevel.hpp"

namespace qs::wayland::toplevel {

ForeignToplevel::ForeignToplevel(ext::ToplevelHandle* handle, QObject* parent)
    : QObject(parent)
    , handle(handle) {
	// clang-format off
	QObject::connect(handle, &ext::ToplevelHandle::closed, this, &ForeignToplevel::onClosed);
	QObject::connect(handle, &ext::ToplevelHandle::appIdChanged, this, &ForeignToplevel::appIdChanged);
	QObject::connect(handle, &ext::ToplevelHandle::titleChanged, this, &ForeignToplevel::titleChanged);
	// clang-format on
}

void ForeignToplevel::onClosed() {
	emit this->closed();
	delete this;
}

QString ForeignToplevel::identifier() const { return this->handle->identifier(); }
QString ForeignToplevel::appId() const { return this->handle->appId(); }
QString ForeignToplevel::title() const { return this->handle->title(); }

ForeignToplevelManager::ForeignToplevelManager() {
	auto* list = ext::ToplevelList::instance();

	QObject::connect(
	    list,
	    &ext::ToplevelList::toplevelReady,
	    this,
	    &ForeignToplevelManager::onToplevelReady
	);

	for (auto* handle: list->readyToplevels()) {
		this->onToplevelReady(handle);
	}
}

ForeignToplevelManager* ForeignToplevelManager::instance() {
	static auto* instance = new ForeignToplevelManager(); // NOLINT
	return instance;
}

ForeignToplevel* ForeignToplevelManager::byIdentifier(const QString& identifier) const {
	return this->mByIdentifier.value(identifier);
}

void ForeignToplevelManager::onToplevelReady(ext::ToplevelHandle* handle) {
	auto* toplevel = new ForeignToplevel(handle, this);

	QObject::connect(
	    toplevel,
	    &ForeignToplevel::closed,
	    this,
	    &ForeignToplevelManager::onToplevelClosed
	);

	// Identifiers are unique and never reused, but a broken compositor shouldn't leave
	// a dangling pointer behind.
	if (!handle->identifier().isEmpty() && !this->mByIdentifier.contains(handle->identifier())) {
		this->mByIdentifier.insert(handle->identifier(), toplevel);
	}

	this->mToplevels.insertObject(toplevel);
}

void ForeignToplevelManager::onToplevelClosed() {
	auto* toplevel = qobject_cast<ForeignToplevel*>(this->sender());

	auto it = this->mByIdentifier.find(toplevel->identifier());
	if (it != this->mByIdentifier.end() && it.value() == toplevel) {
		this->mByIdentifier.erase(it);
	}

	this->mToplevels.removeObject(toplevel);
}

ForeignToplevelListQml::ForeignToplevelListQml(QObject* parent): QObject(parent) {
	// Binds the protocol on first use.
	ForeignToplevelManager::instance();
}

ObjectModel<ForeignToplevel>* ForeignToplevelListQml::toplevels() {
	return ForeignToplevelManager::instance()->toplevels();
}

ForeignToplevel* ForeignToplevelListQml::byIdentifier(const QString& identifier) {
	return ForeignToplevelManager::instance()->byIdentifier(identifier);
}

} // namespace qs::wayland::toplevel
