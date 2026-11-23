/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   dongle_manager.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: valmoral <valmoral@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/06 17:25:30 by valmoral          #+#    #+#             */
/*   Updated: 2026/11/23 16:31:55 by valmoral         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static t_request	get_request(t_coder *coder)
{
	t_request	req;

	req.coder_id = coder->id;
	if (coder->params->scheduler == FIFO)
		req.priority = get_time();
	else
	{
		pthread_mutex_lock(&coder->coder_mutex);
		req.priority = coder->last_compile_start
			+ coder->params->time_to_burnout;
		pthread_mutex_unlock(&coder->coder_mutex);
	}
	return (req);
}

static void	request_dongle(t_coder *coder, t_dongle *dongle)
{
	pthread_mutex_lock(&dongle->mutex);
	heap_insert(&dongle->heap, get_request(coder), coder->params->scheduler);
	while (check_stop(coder) == 0)
	{
		if (dongle->status == STATUS_AVAILABLE
			&& dongle->heap.requests[0].coder_id == coder->id)
		{
			if (get_time() >= dongle->last_release_time
				+ coder->params->dongle_cooldown)
				break ;
			pthread_mutex_unlock(&dongle->mutex);
			usleep(500);
			pthread_mutex_lock(&dongle->mutex);
		}
		else
			pthread_cond_wait(&dongle->cond, &dongle->mutex);
	}
	if (check_stop(coder) == 0)
	{
		heap_extract(&dongle->heap, coder->params->scheduler);
		dongle->status = STATUS_USING;
	}
	pthread_mutex_unlock(&dongle->mutex);
}

static void	release_dongle(t_dongle *dongle)
{
	pthread_mutex_lock(&dongle->mutex);
	dongle->status = STATUS_AVAILABLE;
	dongle->last_release_time = get_time();
	pthread_cond_broadcast(&dongle->cond);
	pthread_mutex_unlock(&dongle->mutex);
}

int	take_dongles(t_coder *coder)
{
	if (coder->id % 2 == 0)
	{
		request_dongle(coder, coder->left_dongle);
		print_status(coder, "has taken a dongle");
		request_dongle(coder, coder->right_dongle);
		print_status(coder, "has taken a dongle");
	}
	else
	{
		request_dongle(coder, coder->right_dongle);
		print_status(coder, "has taken a dongle");
		request_dongle(coder, coder->left_dongle);
		print_status(coder, "has taken a dongle");
	}
	if (check_stop(coder) == 1)
	{
		return_dongles(coder);
		return (1);
	}
	return (0);
}

void	return_dongles(t_coder *coder)
{
	release_dongle(coder->left_dongle);
	release_dongle(coder->right_dongle);
}
