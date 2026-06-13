#include "appmessage.h"

#include <cstdio>
#include <cstdlib>

#include "debug.h"
#include "dict.h"
#include "global.h"
#include "mainwindow.h"

AppMessage::AppMessage(MainWindow &window, Settings &conf, Weather &weather)
    : window_(window), settings_(conf), weather_(weather) {
  app_message_set_context(this);
  app_message_register_inbox_received(AppMessage::HandleInboxReceived);
  app_message_register_inbox_dropped(AppMessage::HandleInboxDropped);
  app_message_register_outbox_failed(AppMessage::HandleOutboxFailed);
  app_message_register_outbox_sent(AppMessage::HandleOutboxSent);
  app_message_open(768, 64);
}

AppMessage::~AppMessage() {
  app_message_deregister_callbacks();
  app_message_set_context(NULL);
}

void AppMessage::HandleInboxReceived(DictionaryIterator *iterator,
                                     void *context) {
  if (context != NULL) {
    (reinterpret_cast<AppMessage *>(context))->OnInboxReceived(iterator);
  }
}

void AppMessage::HandleInboxDropped(AppMessageResult reason, void *context) {
  if (context != NULL) {
    (reinterpret_cast<AppMessage *>(context))->OnInboxDropped(reason);
  }
}

void AppMessage::HandleOutboxSent(DictionaryIterator *iterator, void *context) {
  if (context != NULL) {
    (reinterpret_cast<AppMessage *>(context))->OnOutboxSent(iterator);
  }
}

void AppMessage::HandleOutboxFailed(DictionaryIterator *iterator,
                                    AppMessageResult reason, void *context) {
  if (context != NULL) {
    (reinterpret_cast<AppMessage *>(context))->OnOutboxFailed(iterator, reason);
  }
}

void AppMessage::OnInboxReceived(DictionaryIterator *iter) {
  DEBUG_LOG("Received js Data, Reading");

  Dict dict(iter);
  // Check if it was the jsReady confirmation. Ignore any
  // other messages until we receive it.
  if (!s_jsReady) {
    auto kv = dict.Find(MESSAGE_KEY_jsReady);
    if (!kv) return;

    APP_LOG(APP_LOG_LEVEL_INFO, "jsReady received.");

    if (auto v = kv->IntValue()) {
      s_jsReady = v.value() == 1;
    }
    if (!s_jsReady) return;

    if (settings_.data().enWeather && weather_.stale())
      weather_.RequestUpdate();

    for (auto sub : ready_subscribers_) {
      sub->PhoneReady();
    }

    return;
  }

  // Handle the rest of the message types.
  if (weather_.ProcessMessage(&dict)) {
  } else if (settings_.ProcessMessage(&dict)) {
    window_stack_pop_all(true);
    window_.Show();
  }
}

void AppMessage::OnInboxDropped(AppMessageResult reason) {
  APP_LOG(APP_LOG_LEVEL_ERROR, "Message dropped! [%d]", reason);
}

void AppMessage::OnOutboxSent(DictionaryIterator *iterator) {
  APP_LOG(APP_LOG_LEVEL_INFO, "Outbox send success!");
}

void AppMessage::OnOutboxFailed(DictionaryIterator *iterator,
                                AppMessageResult reason) {
  APP_LOG(APP_LOG_LEVEL_ERROR, "Outbox send failed! [%d]", reason);
}

void AppMessage::Subscribe(ReadySubscriber *sub) {
  ready_subscribers_.push_back(sub);
}

void AppMessage::Unsubscribe(ReadySubscriber *sub) {
  ready_subscribers_.del(sub);
}
